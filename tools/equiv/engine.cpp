// Sonic Rush Adventure equivalence check: runs the original's ARM9 code and the C's over the same cases.
//
// Each job is one function: where the original is in the ROM's modules, and the same function compiled
// from the C, placed at BLOB_BASE. The engine interprets both (ARMv5TE, ARM and Thumb) and compares what
// the rest of the program can see:
//   - the calls, in order, with their arguments and with what a local passed by address holds;
//   - the memory written outside the function's own stack, as it stands at each call and at the end;
//   - the reads and writes of the hardware's registers, in order;
//   - the value returned.
//
// The functions called aren't run: each returns a value made from the case, the same on both sides, and
// fills what its pointer arguments to locals point at. The compilers' arithmetic helpers do run.
//
// Memory nobody has written holds a value made from its address and the case. The cases come from the
// code itself: every value remembers which word of the case it came from, so a branch no case has taken
// is flipped by changing the word its comparison depends on, and a word used as a pointer gets a block of
// its own. The search runs over the original and over the C, so a branch only one of them has is tried too.
//
// usage: engine JOBS OUTPUT [threads] [accesses | quick]          the formats are written and read by check.py
//        engine --cpu PROGRAM                  runs a raw program for the interpreter's own test (cputest.py)
//
// Version 0.1, 30-12-2026. Author: Sebastian Toyos.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int32_t s32;
typedef int64_t s64;

// --------------------
// MEMORY LAYOUT
// --------------------

// The C is placed where a BL still reaches the ROM's modules (32 MB); nothing of the ARM9's lives there.
static const u32 BLOB_BASE = 0x03000000;
// Compiler helpers the C calls that the original has under other names, run natively. One word each.
static const u32 NATIVE_BASE = 0x03F00000;
static const u32 NOWHERE_LOW = 0x70000000; // check.py's names without an address
// The ARM9's fast memory where the game maps it (its crt0's autoload list, GBATEK "DS Memory Control - TCM").
static const u32 ITCM_LOW = 0x01FF8000, ITCM_HIGH = 0x02000000, DTCM_LOW = 0x027E0000, DTCM_HIGH = 0x027E4000;
static const size_t OVERLAYS_END = 11; // the static module and ten overlays come first in the jobs file
static const u32 NATIVE_END = 0x03F01000;
// Where the function under test returns to; reaching it ends the run.
static const u32 RETURN_ADDRESS = 0x03FFFFF0;
// The stack: arguments from STACK_TOP up, the function's own frame below.
static const u32 STACK_TOP = 0x02FF0000;
static const u32 STACK_LOW = 0x02FC0000;
static const u32 STACK_HIGH = 0x02FF4000;
// Hardware registers (GBATEK, "DS Memory Map"): every access counts, in order.
static const u32 IO_LOW = 0x04000000;
static const u32 IO_HIGH = 0x05000000;
// Blocks given to words of the case used as pointers: one of ARENA_STEP bytes each, entered at its middle
// so that a negative offset stays inside.
static const u32 ARENA_LOW = 0x10000000;
static const u32 ARENA_HIGH = 0x50000000;
static const u32 ARENA_STEP = 0x10000;
// Addresses given to words of the case that are called.
static const u32 CODE_LOW = 0x60000000;
static const u32 CODE_HIGH = 0x70000000;
// What the function's own stack holds before it writes there, the same on both sides.
static const u8 STACK_FILL = 0;

// --------------------
// LIMITS
// --------------------

static const u32 STEP_LIMIT = 60000;         // instructions of one run
static const u32 C_STEPS = 4;                // times that for a run of the C, which may do the same in more of them
static const u64 EXPLORE_STEPS = 6000000;    // instructions of the search of one function
static const u32 EXPLORE_RUNS = 3000;        // runs of the search of one function
static const u32 AGAIN_ROUNDS = 24;          // times the search starts again while some instruction hasn't run
static const u32 AGAIN_SEEDS = 24;           // from how many cases each time
static const u32 AGAIN_SEED = 1000;          // the number of the first of them
static const u32 EQUAL_VALUES = 4;           // the different values of half of them
static const u64 AGAIN_STEPS = 3000000;      // instructions of those searches
static const size_t NOTE_LIMIT = 300;       // uses of variables noted in one run
static const int NOTED_CASES = 10;          // cases they are noted for
static const int OPENED = 6;                // times functions are opened to look for the difference inside
static const int REFITS = 60;                // pointers given to one case
static const u32 EVENT_LIMIT = 3000;         // calls and register accesses of one run
static const size_t SNAPSHOT = 0x400;        // bytes compared of a local passed by address
static const u32 LIMIT_CASES = 2;            // cases for each side of the limit of each comparison
static const size_t OTHER_VALUES_OF = 60;     // paths taken again with other values
static const u32 OTHER_VALUES = 4;           // and how many times each
static const u32 LONG = getenv("EQUIV_LONG") ? atoi(getenv("EQUIV_LONG")) : 1; // times both, for the functions that need it
static const int EXTRA_CASES = 16;           // cases without a search, on top of the ones found

// --------------------
// JOBS
// --------------------

enum Kind
{
	KIND_WORD, KIND_U8, KIND_S8, KIND_U16, KIND_S16, KIND_POINTER, KIND_DOUBLE_WORD, KIND_RAW, KIND_VOID,
	KIND_UNKNOWN
};

struct Parameter
{
	u8 kind, constant;
	u16 size; // what a pointer points at, in bytes; how many words a KIND_RAW takes; for a number, the values it can have or 0 (limited)
};

// The values stated for a number (limits.tsv): with bit 15, one of a list, a bit for each value from 0 to 14; without
// it, a count in the low 12 bits and in the rest how far apart they are, less one.
static u32 limited(u32 value, u32 values)
{
	if (!(values & 0x8000))
	{
		u32 count = values & 0xFFF, step = (values >> 12) + 1;
		return value % step == 0 && value / step < count ? value : value % count * step;
	}
	values &= 0x7FFF;
	if (value < 15 && values >> value & 1)
		return value;
	u32 count = 0;
	for (u32 left = values; left; left &= left - 1)
		count++;
	for (u32 skip = value % count; skip; skip--)
		values &= values - 1;
	u32 result = 0;
	while (!(values >> result & 1))
		result++;
	return result;
}

struct Prototype
{
	u32 address, end; // end: only for the functions that run (real)
	u8 module, result, variadic, real;
	std::vector<Parameter> parameters;
};

struct Module
{
	u32 base, bss_end;
	std::vector<u8> data;
};

struct Job
{
	std::string name;
	u32 address, end, entry;
	u8 module, result;
	std::vector<Parameter> parameters;
	std::vector<u8> blob;
	std::vector<u32> code; // the original's instructions
	std::vector<std::pair<u32, u32>> objects; // the variables and tables the C keeps private: address and size
	std::unordered_set<u32> open;             // functions run in place on both sides instead of stood in for
	std::vector<Job> unset; // the same C with its unset variables filled with a pattern and with 0, if it has any
	std::unordered_map<u32, u32> calls; // return address in the C -> how much of r0 to r3 it passes, a nibble each
	std::unordered_map<u64, u32> limits; // the argument words that are always under a limit
};

static std::vector<Module> modules;
static std::vector<std::unordered_map<u32, Prototype>> prototypes; // by module; 0 is the static one
static std::vector<Job> jobs;

static u64 mix(u64 a, u64 b)
{
	u64 h = a ^ (b + 0x9E3779B97F4A7C15ull + (a << 6) + (a >> 2));
	h ^= h >> 30;
	h *= 0xBF58476D1CE4E5B9ull;
	h ^= h >> 27;
	h *= 0x94D049BB133111EBull;
	return h ^ h >> 31;
}

// --------------------
// CASES
// --------------------

// Where a word of the case comes from; with an index and an address it names the word.
enum Origin
{
	FROM_ARGUMENT = 1, // address: number of the argument word
	FROM_MEMORY,       // address: the word's; index: calls made so far, when memory changes with them
	FROM_RESULT,       // index: which call of that function; address: the function, plus 1 for r1
	FROM_FILL,         // index: which call of that function; address: the function, the argument and the offset, mixed
	FROM_REGISTER      // address: the hardware register's; index: number of the read
};

static u64 make_key(Origin origin, u32 address, u32 index)
{
	return (u64)origin << 60 | (u64)(index & 0xFFFFFFF) << 32 | address;
}

struct Case
{
	u32 seed = 0;
	bool changing = false; // memory nobody wrote changes at every call, as if the functions called wrote it
	std::unordered_map<u64, u32> words;
	std::unordered_set<u64> pointers; // the words that are pointers: they don't change
	const std::unordered_map<u64, u32> *limits = nullptr; // the job's

	// The value of a word nothing has set: small numbers mostly, which is what games keep, and some of each kind.
	u32 value(u64 key) const
	{
		if (limits && !limits->empty())
		{
			auto limit = limits->find(key);
			if (limit != limits->end())
				return limited(any_value(key), limit->second);
		}
		return any_value(key);
	}

	u32 any_value(u64 key) const
	{
		auto found = words.find(key);
		if (found != words.end())
			return found->second;
		u64 h = mix(seed * 0x1234567ull + 77, key);
		if (seed >= AGAIN_SEED && seed & 1) // many are equal to another one: a branch may ask for that
			h = mix(seed * 0x1234567ull + 77, (h >> 52) % EQUAL_VALUES);
		u32 low = (u32)h, style = seed == 0 ? 0 : seed == 1 ? 1 : (u32)(h >> 40) % 10;
		if (seed >= AGAIN_SEED && style > 5) // smaller ones, so that a run is short
			return low & (style == 6 ? 0x000F000F : style == 7 ? 0xF : style == 8 ? 0x1F : 0x3F);
		switch (style)
		{
		case 0: return 0;
		case 1: return 1;
		case 2: return low & 3;
		case 3: return low & 0x01010101;
		case 4: return low & 0xFF;
		case 5: return (u32)((s32)(low & 0x1F) - 16);
		case 6: return low & 0x000F000F;
		case 7: return (u32)((s32)(low & 0x3FFFF) - 0x20000);
		case 8: return low & 0x0FFF0FFF;
		default: return low;
		}
	}
};

// How a value in a register follows from a word of the case: ((field + add) << shift), `field` being the
// `size` bytes at `offset` of the word. `exact` is false once something else has been done to it.
struct Source
{
	u64 key = 0;
	u32 add = 0;
	s32 shift = 0;
	u8 size = 4, offset = 0;
	bool exact = false;
	u32 base = 0; // the word is a distance from this pointer, whose own word already has its block
	explicit operator bool() const { return key != 0; }
};

// --------------------
// WHAT A RUN SHOWS
// --------------------

struct Event
{
	enum Type { CALL, READ, WRITE, TRAP } type;
	u32 target;          // the function, or the register's address
	u32 size;            // of a register access; how many words of `words` are arguments of a call
	bool known;          // the call's arguments are known from its prototype
	bool open = false;   // it takes more than its prototype says, or has none: the C's own call tells
	u32 passed = 0;      // of a call of the C, Job::calls
	bool noted = false;  // whether it is there; a register the C doesn't pass is an argument the C left out
	u32 registers[4] = {0, 0, 0, 0};
	std::vector<u32> words;
	std::vector<u8> locals, set; // what the arguments that point at the stack point at, and which bytes were written
	u64 memory;          // the memory written so far
	u32 at;              // the instruction, for the report
};

struct Flip
{
	u32 at;
	bool taken;
	u64 key;
	u32 value;
	int edge; // which side of the limit of a comparison it is, by a number, or -1
};

enum Ending { ENDED, STEPS, EVENTS, BAD_CODE, MISALIGNED, REFIT };

struct Page
{
	u8 data[1024];
	u8 set[1024];
	u8 kept[1024]; // written with what it already held, which `data` has: not a change, but the value from there on
};

struct Run
{
	Ending ending = ENDED;
	std::string why;
	u32 result[2] = {0, 0};
	u64 memory = 0;
	std::vector<Event> events;
	std::unordered_map<u32, Page> pages;
	u32 steps = 0;
};

// --------------------
// THE MACHINE
// --------------------

struct Machine
{
	const Job &job;
	const Case &c;
	const bool original;
	Run &run;

	u32 r[16];
	Source from[16];
	bool n = false, z = false, carry = false, v = false, q = false, thumb = false;
	u32 mode = 0x1F;

	// What set the flags last: a comparison of `left` with `right` (or of their AND, or a result with 0).
	enum { FLAGS_NONE, FLAGS_COMPARE, FLAGS_TEST, FLAGS_ADD, FLAGS_RESULT } flags = FLAGS_NONE;
	Source left_from, right_from;
	u32 left = 0, right = 0;

	u32 calls = 0;
	std::unordered_map<u32, u32> turns; // how often each function has been called
	std::unordered_map<u32, u32> register_reads;
	std::unordered_map<u32, Source> stored; // where the words the function stored came from
	bool exploring = false;
	std::vector<std::string> *accesses = nullptr; // each use of the program's own variables, for learn.py
	u32 pointers = 0;
	size_t limit = (size_t)-1;                    // stop after this many events
	std::unordered_set<u32> *covered = nullptr; // address << 1 | taken, of this run
	std::vector<Flip> *flips = nullptr;
	u64 refit_key = 0;
	u32 refit_value = 0;
	bool refit_plain = false; // it is a distance, not a pointer
	bool native_test = false;

	Machine(const Job &job, const Case &c, bool original, Run &run) : job(job), c(c), original(original), run(run) {}

	void stop(Ending ending, const std::string &why = "")
	{
		if (run.ending == ENDED && !stopped)
		{
			run.ending = ending;
			run.why = why;
		}
		stopped = true;
	}
	bool stopped = false;

	// ---- memory

	static bool in_stack(u32 address) { return address >= STACK_LOW && address < STACK_HIGH; }
	static bool in_io(u32 address) { return address >= IO_LOW && address < IO_HIGH; }

	const Module *image(u32 address) const
	{
		if (job.module && address >= modules[job.module].base && address - modules[job.module].base < modules[job.module].data.size())
			return &modules[job.module];
		if (address >= modules[0].base && address - modules[0].base < modules[0].data.size())
			return &modules[0];
		for (size_t i = OVERLAYS_END; i < modules.size(); i++) // the ITCM and the DTCM
			if (address >= modules[i].base && address - modules[i].base < modules[i].data.size())
				return &modules[i];
		return nullptr;
	}

	// The key of a word of memory nobody has written.
	u64 memory_key(u32 address) const
	{
		u64 fixed = make_key(FROM_MEMORY, address & ~3u, 0);
		if (!c.changing || !calls || c.pointers.count(fixed))
			return fixed;
		return make_key(FROM_MEMORY, address & ~3u, calls);
	}

	u8 initial(u32 address) const
	{
		if (address >= STACK_LOW && address < STACK_TOP)
			return STACK_FILL;
		if (address >= STACK_TOP && address < STACK_HIGH)
			return (u8)(c.value(make_key(FROM_ARGUMENT, 4 + (address - STACK_TOP) / 4, 0)) >> (address & 3) * 8);
		if (const Module *m = image(address))
			return m->data[address - m->base];
		if (address >= BLOB_BASE && address - BLOB_BASE < job.blob.size())
			return job.blob[address - BLOB_BASE];
		return (u8)(c.value(memory_key(address)) >> (address & 3) * 8);
	}

	Page *page(u32 address, bool make)
	{
		auto found = run.pages.find(address >> 10);
		if (found != run.pages.end())
			return &found->second;
		if (!make)
			return nullptr;
		Page &p = run.pages[address >> 10];
		memset(&p, 0, sizeof p);
		return &p;
	}

	bool is_set(u32 address)
	{
		Page *p = page(address, false);
		return p && p->set[address & 1023];
	}

	// Whether a run that wrote `value` here did the same as this one, which wrote it when the memory already held it:
	// where memory changes at every call, the word read at the end isn't the one it wrote.
	bool kept(u32 address, u8 value)
	{
		Page *p = page(address, false);
		return p && !p->set[address & 1023] && p->kept[address & 1023] && p->data[address & 1023] == value;
	}

	u8 peek(u32 address)
	{
		Page *p = page(address, false);
		return p && p->set[address & 1023] ? p->data[address & 1023] : initial(address);
	}

	u32 peek(u32 address, int size)
	{
		u32 value = 0;
		for (int i = 0; i < size; i++)
			value |= (u32)peek(address + i) << 8 * i;
		return value;
	}

	// The argument words a caller stacked belong to the function called, which may reuse them.
	bool counts(u32 address) const { return !in_stack(address); }

	void poke(u32 address, u8 value)
	{
		Page *p = page(address, true);
		u8 &old = p->data[address & 1023], &set = p->set[address & 1023];
		if (counts(address))
		{
			if (set)
				run.memory ^= mix(address, old);
			// Writing what the memory already held is no change: a compiler may leave it out.
			if (!set && value == initial(address))
			{
				old = value;
				p->kept[address & 1023] = 1;
				return;
			}
			run.memory ^= mix(address, value);
		}
		old = value;
		set = 1;
	}

	// Whether an address is of a variable of the program's: not the stack, a register, or a block of the case's.
	bool is_variable(u32 address) const
	{
		return !in_stack(address) && !in_io(address) && !(address >= ARENA_LOW && address < ARENA_HIGH) && good_pointer(address);
	}

	void note(char kind, u32 address, int size, u32 value)
	{
		if (accesses && accesses->size() < NOTE_LIMIT && is_variable(address) && !(original && address >= job.address && address < job.end))
		{
			char text[64];
			snprintf(text, sizeof text, "%c%d %X %X", kind, size, address, value);
			accesses->push_back(text);
		}
	}

	u32 load(u32 address, int size, Source &source)
	{
		source = Source();
		note('r', address, size, 0);
		if (in_io(address))
		{
			u32 number = register_reads[address]++;
			u64 key = make_key(FROM_REGISTER, address, number);
			u32 value = c.value(key);
			if (size < 4)
				value &= (1u << 8 * size) - 1;
			log_register(Event::READ, address, size, value);
			source.key = key;
			source.size = (u8)size;
			source.exact = true;
			return value;
		}
		auto kept = stored.find(address);
		if (kept != stored.end() && kept->second)
			source = kept->second;
		else if (!is_set(address) && !image(address) && !(address >= STACK_LOW && address < STACK_TOP)
		         && !(address >= BLOB_BASE && address - BLOB_BASE < job.blob.size()))
		{
			source.key = address >= STACK_TOP && address < STACK_HIGH ? make_key(FROM_ARGUMENT, 4 + (address - STACK_TOP) / 4, 0)
			                                                          : memory_key(address);
			source.size = (u8)size;
			source.offset = address & 3;
			source.exact = true;
		}
		return peek(address, size);
	}

	void store(u32 address, u32 value, int size, const Source &source)
	{
		if (in_io(address))
		{
			log_register(Event::WRITE, address, size, value);
			return;
		}
		note('w', address, size, size == 4 ? value : value & ((1u << 8 * size) - 1));
		if (accesses && size == 4 && is_variable(value)) // a pointer to a variable, by which of those it is
			note('p', value, (int)++pointers, 0);
		for (int i = 0; i < size; i++)
			poke(address + i, (u8)(value >> 8 * i));
		stored[address] = source;
		for (u32 near = address & ~3u; near < address + size; near++)
			if (near != address)
				stored.erase(near);
	}

	void log_register(Event::Type type, u32 address, u32 size, u32 value)
	{
		Event e;
		e.type = type;
		e.target = address;
		e.size = size;
		e.known = true;
		if (type == Event::WRITE)
			e.words.push_back(size == 4 ? value : value & ((1u << 8 * size) - 1));
		e.memory = 0;
		e.at = at;
		add_event(e);
	}

	void add_event(Event &e)
	{
		if (run.events.size() >= EVENT_LIMIT * LONG)
			return stop(EVENTS, "too many calls");
		run.events.push_back(std::move(e));
		if (run.events.size() >= limit)
			stopped = true;
	}

	// ---- changing the case

	// The word of the case that makes the value `source` describes be `target`; false when it can't be worked out.
	bool invert(const Source &source, u32 target, u32 &word) const
	{
		if (!source)
			return false;
		u32 field = source.shift > 0 ? target >> source.shift : target << -source.shift;
		field -= source.add;
		word = c.value(source.key);
		if (source.size == 4)
			word = field;
		else
		{
			u32 mask = ((1u << 8 * source.size) - 1) << 8 * source.offset;
			word = (word & ~mask) | (field << 8 * source.offset & mask);
		}
		return word != c.value(source.key);
	}

	static u32 arena(u64 key) { return ARENA_LOW + (u32)(mix(key, 0xA2EA) % ((ARENA_HIGH - ARENA_LOW) / ARENA_STEP)) * ARENA_STEP + ARENA_STEP / 2; }

	bool good_pointer(u32 address) const
	{
		return (address >= ARENA_LOW && address < ARENA_HIGH) || image(address) || in_stack(address) || in_io(address)
		       || (address >= modules[0].base && address < modules[0].bss_end)
		       || (address >= ITCM_LOW && address < ITCM_HIGH) || (address >= DTCM_LOW && address < DTCM_HIGH)
		       || (job.module && address >= modules[job.module].base && address < modules[job.module].bss_end)
		       || (address >= BLOB_BASE && address - BLOB_BASE < job.blob.size()) || (address >= 0x05000000 && address < 0x08000000);
	}

	// A word of the case used as an address gets a block of its own, and the run starts again.
	bool refit(u32 base, const Source &source, u32 address, int size)
	{
		bool aligned = !(address & (size - 1));
		if (native_test || (aligned && good_pointer(address)))
			return false;
		if (source.base && source.size == 4 && source.shift == 0)
		{
			refit_key = source.key;
			refit_value = source.base + (u32)(mix(source.key, 0xD157) % (ARENA_STEP / 8)) * 4 - source.add;
			refit_plain = true;
			stop(REFIT);
			return true;
		}
		if (source && source.size == 4 && source.shift == 0 && !(good_pointer(base) && !(base & 3)))
		{
			refit_key = source.key;
			refit_value = arena(source.key) - source.add;
			stop(REFIT);
			return true;
		}
		if (!aligned)
			stop(MISALIGNED, "misaligned access");
		return !aligned;
	}

	void consider(u32 where, bool taken)
	{
		if (!exploring)
			return;
		covered->insert(where << 1 | (taken ? 1 : 0));
		if (flags == FLAGS_NONE || (!left_from && !right_from))
			return;
		u32 word;
		auto add = [&](const Source &source, u32 target, int edge = -1) {
			if (invert(source, target, word))
				flips->push_back({where, !taken, source.key, word, edge});
		};
		if (flags == FLAGS_COMPARE)
		{
			for (int d = -1; d <= 1; d++)
			{
				add(left_from, right + d, d + 1);
				add(right_from, left + d, d + 4);
			}
			add(left_from, right + 0x1000);
			add(left_from, right - 0x1000);
		}
		else if (flags == FLAGS_ADD)
		{
			for (int d = -1; d <= 1; d++)
				add(left_from, 0u - right + d, d + 1);
		}
		else if (flags == FLAGS_TEST)
		{
			u32 bit = right & (0u - right);
			add(left_from, left & ~right);
			add(left_from, left | right);
			add(left_from, left | bit);
			add(left_from, left ^ bit);
			bit = left & (0u - left);
			add(right_from, right & ~left);
			add(right_from, right | bit);
		}
		else
		{
			add(left_from, 0, 0);
			add(left_from, 1, 1);
			add(left_from, 0xFFFFFFFF, 2);
			add(left_from, left ^ 0x80000000);
		}
	}

	// ---- calls

	const Prototype *prototype(u32 address) const
	{
		auto &own = prototypes[job.module];
		auto found = own.find(address & ~1u);
		if (found != own.end())
			return &found->second;
		found = prototypes[0].find(address & ~1u);
		return found != prototypes[0].end() ? &found->second : nullptr;
	}

	std::vector<std::pair<u32, u32>> running; // the helpers that run for real

	bool executable(u32 address) const
	{
		if (native_test)
			return true;
		if (original ? address >= job.address && address < job.end : address >= BLOB_BASE && address - BLOB_BASE < job.blob.size())
			return true;
		for (auto &range : running)
			if (address >= range.first && address < range.second)
				return true;
		return false;
	}

	u32 argument_word(int number) { return number < 4 ? r[number] : peek(r[13] + 4 * (number - 4), 4); }

	static u32 narrow(u32 value, u8 kind)
	{
		switch (kind)
		{
		case KIND_U8: return value & 0xFF;
		case KIND_S8: return (u32)(s32)(int8_t)value;
		case KIND_U16: return value & 0xFFFF;
		case KIND_S16: return (u32)(s32)(int16_t)value;
		default: return value;
		}
	}

	void call(u32 target)
	{
		const Prototype *p = prototype(target);
		Event e;
		e.type = Event::CALL;
		e.target = target & ~1u;
		e.known = p && p->result != KIND_UNKNOWN;
		e.memory = run.memory;
		e.at = at;
		calls++;
		// What a call gives doesn't depend on the calls of others before it, whose order can be the compiler's.
		u32 turn = accesses || e.target >= NOWHERE_LOW ? calls : ++turns[e.target];
		u32 giver = accesses || e.target >= NOWHERE_LOW ? 0 : e.target;
		e.open = !e.known || p->variadic;
		for (int i = 0; i < 4; i++)
			e.registers[i] = r[i] >= STACK_LOW && r[i] < STACK_TOP ? STACK_LOW : r[i];
		if (!original)
		{
			auto found = job.calls.find(r[14] & ~1u);
			e.noted = found != job.calls.end();
			e.passed = e.noted ? found->second : 0;
		}
		std::vector<std::pair<u32, u32>> fills; // the argument and its size
		int word = 0;
		if (e.known)
		{
			for (const Parameter &parameter : p->parameters)
			{
				u32 value = argument_word(word);
				if (parameter.kind == KIND_DOUBLE_WORD || parameter.kind == KIND_RAW)
				{
					int count = parameter.kind == KIND_RAW ? parameter.size : 2;
					for (int i = 0; i < count; i++)
						e.words.push_back(argument_word(word++));
					continue;
				}
				if (parameter.kind == KIND_POINTER && value >= STACK_LOW && value < STACK_TOP)
				{
					u32 size = (u32)std::min<size_t>(parameter.size, SNAPSHOT);
					for (u32 i = 0; i < size; i++)
					{
						e.locals.push_back(peek(value + i));
						e.set.push_back(is_set(value + i));
					}
					if (!parameter.constant)
						fills.push_back({(u32)word, size});
					value = STACK_LOW; // a local's address is each compiler's own
				}
				e.words.push_back(narrow(value, parameter.kind));
				word++;
			}
		}
		e.size = (u32)e.words.size();
		if (accesses && accesses->size() < NOTE_LIMIT) // which call of the run it is, for the functions without a place
		{
			char text[64];
			snprintf(text, sizeof text, "f%u %X 0", calls, e.target);
			accesses->push_back(text);
		}
		for (int i = 0; accesses && i < (e.known ? (int)e.words.size() : 0); i++)
			note('a', e.words[i], i, e.target);
		add_event(e);
		for (auto &fill : fills)
		{
			u32 base = argument_word(fill.first);
			for (u32 offset = 0; offset < fill.second; offset += 4)
			{
				u64 key = make_key(FROM_FILL, (u32)mix(giver, fill.first << 16 | offset), turn);
				u32 value = c.value(key);
				u32 count = std::min<u32>(4, fill.second - offset);
				for (u32 i = 0; i < count; i++)
					poke(base + offset + i, (u8)(value >> 8 * i));
				Source source;
				source.key = key;
				source.exact = true;
				stored[base + offset] = source;
			}
		}
		u8 result = p ? p->result : KIND_UNKNOWN;
		for (int i = 0; i < 4; i++)
		{
			// What a call leaves in the registers it may use is nobody's business; a value that stands out.
			r[i] = 0xDEAD0000 + i;
			from[i] = Source();
		}
		r[12] = 0xDEAD000C;
		from[12] = Source();
		flags = FLAGS_NONE;
		if (result != KIND_VOID)
		{
			from[0].key = make_key(FROM_RESULT, giver, turn);
			from[0].exact = true;
			from[0].size = result == KIND_U8 || result == KIND_S8 ? 1 : result == KIND_U16 || result == KIND_S16 ? 2 : 4;
			r[0] = narrow(c.value(from[0].key), result);
			// A long function gets more pointers than a case is run again for: they are ones from the start.
			if (LONG > 1 && result == KIND_POINTER && !c.words.count(from[0].key))
				r[0] = arena(from[0].key);
			if (result == KIND_DOUBLE_WORD)
			{
				from[1].key = make_key(FROM_RESULT, giver | 1, turn);
				from[1].exact = true;
				r[1] = c.value(from[1].key);
			}
		}
	}

	static float to_float(u32 bits)
	{
		float value;
		memcpy(&value, &bits, 4);
		return value;
	}
	static u32 from_float(float value)
	{
		u32 bits;
		memcpy(&bits, &value, 4);
		return bits;
	}
	double pair(int low) const
	{
		u64 bits = (u64)r[low + 1] << 32 | r[low];
		double value;
		memcpy(&value, &bits, 8);
		return value;
	}
	void set_pair(int low, u64 bits)
	{
		r[low] = (u32)bits;
		r[low + 1] = (u32)(bits >> 32);
	}
	void set_pair(int low, double value)
	{
		u64 bits;
		memcpy(&bits, &value, 8);
		set_pair(low, bits);
	}

	// The helpers GCC calls (RTABI, ARM IHI 0043); check.py gives them these numbers, in this order.
	void native(u32 number)
	{
		Source none;
		u64 a = (u64)r[1] << 32 | r[0], b = (u64)r[3] << 32 | r[2];
		u32 count;
		switch (number)
		{
		case 0: // __aeabi_idiv, __aeabi_idivmod: the original's own _s32_div_f and _u32_div_f give the dividend and 0 for 0
		case 1: // __aeabi_uidiv, __aeabi_uidivmod
		{
			u32 x = r[0], y = r[1];
			if (!y) { r[0] = x; r[1] = 0; }
			else if (number) { r[0] = x / y; r[1] = x % y; }
			else { r[0] = (u32)((s64)(s32)x / (s32)y); r[1] = (u32)((s64)(s32)x % (s32)y); }
			break;
		}
		case 2: // __aeabi_ldivmod: the original's _ll_div and _ll_mod give the dividend back when they divide by 0
			if (!b) { set_pair(2, a); set_pair(0, a); }
			else if (b == ~0ull) { set_pair(0, 0 - a); set_pair(2, (u64)0); }
			else { set_pair(0, (u64)((s64)a / (s64)b)); set_pair(2, (u64)((s64)a % (s64)b)); }
			break;
		case 3: // __aeabi_uldivmod
			if (!b) { set_pair(2, a); set_pair(0, a); }
			else { set_pair(0, a / b); set_pair(2, a % b); }
			break;
		case 4: set_pair(0, a * b); break;                                                       // __aeabi_lmul
		case 5: set_pair(0, r[2] & 0xC0 ? 0 : a << (r[2] & 63)); break;                         // __aeabi_llsl
		case 6: set_pair(0, r[2] & 0xC0 ? 0 : a >> (r[2] & 63)); break;                         // __aeabi_llsr
		case 7: set_pair(0, (u64)((s64)a >> (r[2] & 0xC0 ? 63 : r[2] & 63))); break;            // __aeabi_lasr
		case 8: // memcpy, __aeabi_memcpy*
		case 9: // memmove
		{
			count = r[2];
			if (count > 0x10000)
				return stop(STEPS, "a copy too long");
			std::vector<u8> bytes(count);
			std::vector<Source> sources(count);
			for (u32 i = 0; i < count; i++)
				bytes[i] = (u8)load(r[1] + i, 1, none);
			for (u32 i = 0; i + 4 <= count; i += 4)
				load(r[1] + i, 4, sources[i]);
			for (u32 i = 0; i < count; i++)
				store(r[0] + i, bytes[i], 1, Source());
			for (u32 i = 0; i + 4 <= count; i += 4)
				stored[r[0] + i] = sources[i];
			break;
		}
		case 10: // memset(pointer, value, count)
		case 11: // __aeabi_memset(pointer, count, value)
		case 12: // __aeabi_memclr(pointer, count)
			count = number == 10 ? r[2] : r[1];
			if (count > 0x10000)
				return stop(STEPS, "a fill too long");
			for (u32 i = 0; i < count; i++)
				store(r[0] + i, number == 12 ? 0 : (u8)(number == 10 ? r[1] : r[2]), 1, Source());
			break;
		case 13: r[0] = from_float(to_float(r[0]) + to_float(r[1])); break;                      // __aeabi_fadd
		case 14: r[0] = from_float(to_float(r[0]) - to_float(r[1])); break;                      // __aeabi_fsub
		case 15: r[0] = from_float(to_float(r[0]) * to_float(r[1])); break;                      // __aeabi_fmul
		case 16: r[0] = from_float(to_float(r[0]) / to_float(r[1])); break;                      // __aeabi_fdiv
		case 17: r[0] = from_float((float)(s32)r[0]); break;                                     // __aeabi_i2f
		case 18: r[0] = from_float((float)r[0]); break;                                          // __aeabi_ui2f
		case 19: // __aeabi_f2iz
		{
			float x = to_float(r[0]);
			r[0] = x != x ? 0 : x >= 2147483648.0f ? 0x7FFFFFFF : x <= -2147483648.0f ? 0x80000000 : (u32)(s32)x;
			break;
		}
		case 20: // __aeabi_f2uiz
		{
			float x = to_float(r[0]);
			r[0] = !(x > 0) ? 0 : x >= 4294967296.0f ? 0xFFFFFFFF : (u32)x;
			break;
		}
		case 21: r[0] = to_float(r[0]) == to_float(r[1]); break;                                 // __aeabi_fcmpeq
		case 22: r[0] = to_float(r[0]) < to_float(r[1]); break;                                  // __aeabi_fcmplt
		case 23: r[0] = to_float(r[0]) <= to_float(r[1]); break;                                 // __aeabi_fcmple
		case 24: r[0] = to_float(r[0]) >= to_float(r[1]); break;                                 // __aeabi_fcmpge
		case 25: r[0] = to_float(r[0]) > to_float(r[1]); break;                                  // __aeabi_fcmpgt
		case 26: set_pair(0, pair(0) + pair(2)); break;                                          // __aeabi_dadd
		case 27: set_pair(0, pair(0) - pair(2)); break;                                          // __aeabi_dsub
		case 28: set_pair(0, pair(0) * pair(2)); break;                                          // __aeabi_dmul
		case 29: set_pair(0, pair(0) / pair(2)); break;                                          // __aeabi_ddiv
		case 30: set_pair(0, (double)to_float(r[0])); break;                                     // __aeabi_f2d
		case 31: r[0] = from_float((float)pair(0)); break;                                       // __aeabi_d2f
		case 32: set_pair(0, (double)(s32)r[0]); break;                                          // __aeabi_i2d
		case 33: set_pair(0, (double)r[0]); break;                                               // __aeabi_ui2d
		case 34: // __aeabi_d2iz
		{
			double x = pair(0);
			r[0] = x != x ? 0 : x >= 2147483648.0 ? 0x7FFFFFFF : x <= -2147483649.0 ? 0x80000000 : (u32)(s32)x;
			break;
		}
		case 35: // __aeabi_d2uiz
		{
			double x = pair(0);
			r[0] = !(x > 0) ? 0 : x >= 4294967296.0 ? 0xFFFFFFFF : (u32)x;
			break;
		}
		// libgcc's of before the RTABI: a remainder of its own, and comparisons that give a number to compare with 0.
		case 36: r[0] = r[1] ? (u32)((s64)(s32)r[0] % (s32)r[1]) : 0; break; // __modsi3: the original leaves the 0 it divided by
		case 37: r[0] = r[1] ? r[0] % r[1] : 0; break;                       // __umodsi3
		case 38: set_pair(0, !b ? a : b == ~0ull ? (u64)0 : (u64)((s64)a % (s64)b)); break; // __moddi3
		case 39: set_pair(0, !b ? a : a % b); break;                                        // __umoddi3
		case 40: case 41: // __eqsf2, __nesf2, __ltsf2, __lesf2; __gtsf2, __gesf2
		{
			float x = to_float(r[0]), y = to_float(r[1]);
			r[0] = x == y ? 0 : x < y ? -1 : x > y ? 1 : number == 40 ? 1 : -1;
			break;
		}
		case 42: case 43: // the same of doubles
		{
			double x = pair(0), y = pair(2);
			r[0] = x == y ? 0 : x < y ? -1 : x > y ? 1 : number == 42 ? 1 : -1;
			break;
		}
		default: return stop(BAD_CODE, "no such helper");
		}
		for (int i = 0; i < 4; i++)
			from[i] = Source();
		r[12] = 0xDEAD000C;
	}

	// Continue at `target`, or stand in for the function there.
	void go(u32 target, bool link, const Source &source)
	{
		if (stopped)
			return;
		if (target == RETURN_ADDRESS)
		{
			run.result[0] = r[0];
			run.result[1] = r[1];
			stopped = true;
			return;
		}
		u32 address = target & ~1u;
		bool own_entry = original && link && address == job.address;
		if (!native_test && address >= NATIVE_BASE && address < NATIVE_END)
		{
			native((address - NATIVE_BASE) / 4);
			return back();
		}
		if (executable(address) && !own_entry)
		{
			thumb = target & 1;
			r[15] = thumb ? address : address & ~3u;
			return;
		}
		const Prototype *p = prototype(address);
		if (p && p->end && (p->real || job.open.count(address)) && (running.size() < 4000))
		{
			running.push_back({p->address & ~1u, p->end});
			thumb = target & 1;
			r[15] = address;
			return;
		}
		if (!p && !(address >= CODE_LOW && address < CODE_HIGH) && source && source.size == 4 && source.shift == 0
		    && !(image(address) && address >= 0x02000000))
		{
			refit_key = source.key;
			refit_value = CODE_LOW + (u32)(mix(source.key, 0xC0DE) & 0xFFFFFF) * 16 - source.add;
			return stop(REFIT);
		}
		call(target);
		back();
	}

	// Return from a function that was stood in for.
	void back()
	{
		if (stopped)
			return;
		u32 link = r[14];
		if (link == RETURN_ADDRESS)
		{
			run.result[0] = r[0];
			run.result[1] = r[1];
			stopped = true;
			return;
		}
		thumb = link & 1;
		r[15] = link & ~1u;
	}

	// ---- the instructions

	u32 at = 0;

	bool condition(u32 code) const
	{
		switch (code)
		{
		case 0: return z;
		case 1: return !z;
		case 2: return carry;
		case 3: return !carry;
		case 4: return n;
		case 5: return !n;
		case 6: return v;
		case 7: return !v;
		case 8: return carry && !z;
		case 9: return !carry || z;
		case 10: return n == v;
		case 11: return n != v;
		case 12: return !z && n == v;
		case 13: return z || n != v;
		default: return true;
		}
	}

	void set_nz(u32 value)
	{
		n = value >> 31;
		z = !value;
	}

	void remember(int kind, u32 a, const Source &a_from, u32 b, const Source &b_from)
	{
		flags = (decltype(flags))kind;
		left = a;
		left_from = a_from;
		right = b;
		right_from = b_from;
	}

	u32 add_flags(u32 a, u32 b, u32 in, bool set)
	{
		u64 wide = (u64)a + b + in;
		u32 value = (u32)wide;
		if (set)
		{
			set_nz(value);
			carry = wide >> 32;
			v = (~(a ^ b) & (a ^ value)) >> 31;
		}
		return value;
	}

	// How a shifted value follows from the case.
	static Source shifted(Source s, int kind, u32 amount)
	{
		if (!s || !amount)
			return s;
		if (kind == 0)
			s.shift += amount;
		else if (kind == 1 || kind == 2)
			s.shift -= amount;
		else
			s.exact = false;
		if (s.shift > 31 || s.shift < -31)
			return Source();
		return s;
	}

	Source plus(Source a, u32 a_value, Source b, u32 b_value, bool minus) const
	{
		if (a && b)
		{
			// Two parts of the case: the one that looks like an address leads.
			bool lead = a_value >= 0x02000000 || b_value < 0x02000000;
			// A parameter with stated values is an index: the other one is the pointer, whatever it looks like.
			bool index_a = c.limits && c.limits->count(a.key), index_b = c.limits && c.limits->count(b.key);
			if (index_a != index_b)
				lead = index_b;
			if (!lead && !minus)
				std::swap(a, b), std::swap(a_value, b_value);
			// A pointer that is one already stays, and the distance from it is what a refit changes: moving the
			// pointer would read another distance there, and never settle.
			if (!minus && good_pointer(a_value) && !good_pointer(b_value) && b.size == 4 && b.shift == 0 && !index_b)
			{
				b.base = a_value;
				std::swap(a, b), std::swap(a_value, b_value);
			}
			b = Source();
		}
		if (a)
		{
			if (a.shift == 0)
				a.add += minus ? 0u - b_value : b_value;
			else
				a.exact = false;
			return a;
		}
		if (b && !minus)
			return plus(b, b_value, Source(), a_value, false);
		b.exact = false;
		return minus ? Source() : b;
	}

	u32 shift_value(u32 value, int kind, u32 amount, bool immediate, bool &out)
	{
		out = carry;
		if (immediate && amount == 0)
		{
			if (kind == 0)
				return value;
			if (kind == 3) // RRX
			{
				out = value & 1;
				return value >> 1 | (carry ? 0x80000000u : 0);
			}
			amount = 32;
		}
		if (!amount)
			return value;
		switch (kind)
		{
		case 0:
			out = amount <= 32 && value >> (32 - amount) & 1;
			if (amount == 32)
				out = value & 1;
			return amount < 32 ? value << amount : 0;
		case 1:
			out = amount <= 32 && value >> (amount - 1) & 1;
			return amount < 32 ? value >> amount : 0;
		case 2:
			if (amount >= 32)
			{
				out = value >> 31;
				return (u32)((s32)value >> 31);
			}
			out = value >> (amount - 1) & 1;
			return (u32)((s32)value >> amount);
		default:
			amount &= 31;
			if (amount)
				value = value >> amount | value << (32 - amount);
			out = value >> 31;
			return value;
		}
	}

	u32 reg(int number, u32 ahead) const { return number == 15 ? r[15] + ahead : r[number]; }

	void write_register(int number, u32 value, const Source &source)
	{
		if (number == 15)
			go(value & ~1u, false, source); // ARMv5: only BX, BLX, LDR and LDM change the state
		else
		{
			r[number] = value;
			from[number] = source;
		}
	}

	void branch_exchange(u32 value, const Source &source, bool link = false) { go(value, link, source); }

	void data(int op, bool set, int rd, u32 a, const Source &a_from, u32 b, const Source &b_from, bool shift_carry)
	{
		u32 value = 0;
		Source source;
		bool logic = false;
		switch (op)
		{
		case 0: case 8: // AND, TST
			value = a & b;
			logic = true;
			source = a_from ? a_from : b_from;
			source.exact = false;
			break;
		case 1: case 9: // EOR, TEQ
			value = a ^ b;
			logic = true;
			source = a_from ? a_from : b_from;
			source.exact = false;
			break;
		case 2: case 10: // SUB, CMP
			value = add_flags(a, ~b, 1, set);
			source = plus(a_from, a, b_from, b, true);
			break;
		case 3: // RSB
			value = add_flags(b, ~a, 1, set);
			source = plus(b_from, b, a_from, a, true);
			break;
		case 4: case 11: // ADD, CMN
			value = add_flags(a, b, 0, set);
			source = plus(a_from, a, b_from, b, false);
			break;
		case 5: value = add_flags(a, b, carry, set); break;  // ADC
		case 6: value = add_flags(a, ~b, carry, set); break; // SBC
		case 7: value = add_flags(b, ~a, carry, set); break; // RSC
		case 12: // ORR
			value = a | b;
			logic = true;
			source = a_from ? a_from : b_from;
			source.exact = false;
			break;
		case 13: // MOV
			value = b;
			logic = true;
			source = b_from;
			break;
		case 14: // BIC
			value = a & ~b;
			logic = true;
			source = a_from;
			source.exact = false;
			break;
		default: // MVN
			value = ~b;
			logic = true;
			source = b_from;
			source.exact = false;
			break;
		}
		if (set)
		{
			if (logic)
			{
				set_nz(value);
				carry = shift_carry;
			}
			if (op == 10 || op == 2)
				remember(FLAGS_COMPARE, a, a_from, b, b_from);
			else if (op == 3)
				remember(FLAGS_COMPARE, b, b_from, a, a_from);
			else if (op == 11 || op == 4)
				remember(FLAGS_ADD, a, a_from, b, b_from);
			else if (op == 8 || op == 0)
				remember(FLAGS_TEST, a, a_from, b, b_from);
			else if (op == 9)
				remember(FLAGS_COMPARE, a, a_from, b, b_from);
			else if (op == 13)
				remember(FLAGS_RESULT, value, source, 0, Source());
			else if (op != 5 && op != 6 && op != 7)
				remember(FLAGS_RESULT, value, source, 0, Source());
			else
				flags = FLAGS_NONE;
		}
		if (op < 8 || op > 11)
			write_register(rd, value, source);
	}

	// One load or store with its address worked out; `base` is what a refit would change.
	bool prepare(u32 base, const Source &base_from, u32 address, int size)
	{
		if (stopped)
			return false;
		return !refit(base, base_from, address, size);
	}

	void multiple(u32 address, u32 list, bool is_load, int base, u32 base_after, bool writeback, bool to_thumb)
	{
		if (!prepare(r[base], from[base], address, 4))
			return;
		u32 values[16];
		Source sources[16];
		u32 where = address;
		u32 first_base = r[base];
		for (int i = 0; i < 16; i++)
			if (list >> i & 1)
			{
				if (is_load)
					values[i] = load(where, 4, sources[i]);
				else
				{
					u32 value = i == 15 ? r[15] + 8 : i == base && (list & ((1u << i) - 1)) && writeback ? base_after : i == base ? first_base : r[i];
					store(where, value, 4, i == 15 ? Source() : from[i]);
				}
				where += 4;
			}
		if (stopped)
			return;
		if (writeback)
		{
			Source s = from[base];
			if (s)
				s = plus(s, first_base, Source(), base_after - first_base, false);
			r[base] = base_after;
			from[base] = s;
		}
		if (is_load)
		{
			for (int i = 0; i < 15; i++)
				if (list >> i & 1)
				{
					r[i] = values[i];
					from[i] = sources[i];
				}
			if (list >> 15 & 1)
				branch_exchange(values[15], sources[15]);
		}
		(void)to_thumb;
	}

	static s32 half(u32 value, bool top) { return (int16_t)(top ? value >> 16 : value); }

	u32 saturate(s64 value)
	{
		if (value > 0x7FFFFFFFll) { q = true; return 0x7FFFFFFF; }
		if (value < -0x80000000ll) { q = true; return 0x80000000; }
		return (u32)value;
	}

	void bad(u32 w)
	{
		char text[64];
		snprintf(text, sizeof text, "instruction %08X at %08X", w, at);
		stop(BAD_CODE, text);
	}

	void step_arm()
	{
		at = r[15];
		u32 w = peek(at, 4);
		u32 cond = w >> 28;
		if (cond < 14)
		{
			bool taken = condition(cond);
			consider(at, taken);
			if (!taken)
			{
				r[15] += 4;
				return;
			}
		}
		else if (exploring)
			covered->insert(at << 1 | 1);
		if (cond == 15)
		{
			if ((w & 0x0E000000) == 0x0A000000) // BLX label
			{
				u32 offset = (w & 0xFFFFFF) << 2;
				offset -= (offset & 0x2000000) << 1;
				r[14] = at + 4;
				from[14] = Source();
				return branch_exchange(at + 8 + offset + (w >> 23 & 2) | 1, Source(), true);
			}
			if ((w & 0x0D70F000) == 0x0550F000) // PLD
			{
				r[15] += 4;
				return;
			}
			return bad(w);
		}
		int rn = w >> 16 & 15, rd = w >> 12 & 15, rs = w >> 8 & 15, rm = w & 15;
		u32 next = at + 4;
		switch (w >> 25 & 7)
		{
		case 0:
			if ((w & 0x90) == 0x90 && !(w >> 25 & 1))
			{
				if ((w & 0x60) == 0)
				{
					if ((w & 0x0FC000F0) == 0x00000090) // MUL, MLA
					{
						u32 value = r[rm] * r[rs] + (w >> 21 & 1 ? r[rd] : 0);
						Source s = from[rm] ? from[rm] : from[rs];
						s.exact = false;
						if (w >> 21 & 1 && from[rd]) // a row of a table: its address is in the addition
							s = plus(s, r[rm] * r[rs], from[rd], r[rd], false);
						if (w >> 20 & 1)
						{
							set_nz(value);
							remember(FLAGS_RESULT, value, s, 0, Source());
						}
						r[rn] = value;
						from[rn] = s;
						r[15] = next;
						return;
					}
					if ((w & 0x0F8000F0) == 0x00800090) // UMULL, UMLAL, SMULL, SMLAL
					{
						u64 value = w >> 22 & 1 ? (u64)((s64)(s32)r[rm] * (s32)r[rs]) : (u64)r[rm] * r[rs];
						if (w >> 21 & 1)
							value += (u64)r[rn] << 32 | r[rd];
						Source s = from[rm] ? from[rm] : from[rs];
						s.exact = false;
						if (w >> 20 & 1)
						{
							n = value >> 63;
							z = !value;
							flags = FLAGS_NONE;
						}
						r[rd] = (u32)value;
						r[rn] = (u32)(value >> 32);
						from[rd] = from[rn] = s;
						r[15] = next;
						return;
					}
					if ((w & 0x0FB00FF0) == 0x01000090) // SWP, SWPB
					{
						int size = w >> 22 & 1 ? 1 : 4;
						u32 address = r[rn];
						if (!prepare(address, from[rn], address, size))
							return;
						Source s, s_new = from[rm];
						u32 value = load(address, size, s), stored_value = r[rm];
						store(address, stored_value, size, s_new);
						r[rd] = value;
						from[rd] = s;
						r[15] = next;
						return;
					}
					return bad(w);
				}
				// Halfwords, signed bytes and pairs of words.
				u32 offset = w >> 22 & 1 ? (w >> 4 & 0xF0) | (w & 15) : r[rm];
				u32 base = reg(rn, 8), moved = w >> 23 & 1 ? base + offset : base - offset;
				u32 address = w >> 24 & 1 ? moved : base;
				bool is_load = w >> 20 & 1;
				int kind = w >> 5 & 3, size = kind == 2 && is_load ? 1 : 2;
				bool two = !is_load && kind != 1;
				Source base_from = rn == 15 ? Source() : plus(from[rn], base, Source(), address - base, false);
				Source index_from = w >> 22 & 1 ? Source() : from[rm];
				if (!prepare(base, rn == 15 ? Source() : from[rn], address, two ? 4 : size))
					return;
				(void)base_from;
				(void)index_from;
				u32 value = 0, second = 0;
				Source s, s2;
				if (two)
				{
					bool pair_load = kind == 2;
					if (pair_load)
					{
						value = load(address, 4, s);
						second = load(address + 4, 4, s2);
					}
					else
					{
						store(address, r[rd], 4, from[rd]);
						store(address + 4, r[rd + 1], 4, from[rd + 1]);
					}
					is_load = pair_load;
				}
				else if (is_load)
				{
					value = load(address, size, s);
					if (kind == 2)
						value = (u32)(s32)(int8_t)value;
					else if (kind == 3)
						value = (u32)(s32)(int16_t)value;
				}
				else
					store(address, r[rd] & 0xFFFF, 2, from[rd]);
				if (stopped)
					return;
				if (!(w >> 24 & 1) || w >> 21 & 1)
				{
					from[rn] = plus(from[rn], base, Source(), moved - base, false);
					r[rn] = moved;
				}
				if (is_load)
				{
					r[rd] = value;
					from[rd] = s;
					if (two)
					{
						r[rd + 1] = second;
						from[rd + 1] = s2;
					}
				}
				r[15] = next;
				return;
			}
			if ((w & 0x01900000) == 0x01000000) // the instructions in the place of TST..CMN without S
			{
				if ((w & 0x0FFFFFD0) == 0x012FFF10) // BX, BLX register
				{
					u32 target = reg(rm, 8);
					Source s = rm == 15 ? Source() : from[rm];
					bool link = w >> 5 & 1;
					if (link)
					{
						r[14] = next;
						from[14] = Source();
					}
					return branch_exchange(target, s, link);
				}
				if ((w & 0x0FFF0FF0) == 0x016F0F10) // CLZ
				{
					u32 value = r[rm], count = 0;
					while (count < 32 && !(value >> (31 - count) & 1))
						count++;
					Source s = from[rm];
					s.exact = false;
					r[rd] = count;
					from[rd] = s;
					r[15] = next;
					return;
				}
				if ((w & 0x0F900FF0) == 0x01000050) // QADD, QSUB, QDADD, QDSUB
				{
					s64 b = (s32)r[rn];
					if (w >> 22 & 1)
						b = (s32)saturate(b * 2);
					u32 value = saturate(w >> 21 & 1 ? (s64)(s32)r[rm] - b : (s64)(s32)r[rm] + b);
					Source s = from[rm];
					s.exact = false;
					r[rd] = value;
					from[rd] = s;
					r[15] = next;
					return;
				}
				if ((w & 0x0F900090) == 0x01000080) // SMLAxy, SMLAWy, SMULWy, SMLALxy, SMULxy
				{
					bool x = w >> 5 & 1, y = w >> 6 & 1;
					int op = w >> 21 & 3;
					Source s = from[rm] ? from[rm] : from[rs];
					s.exact = false;
					if (op == 2)
					{
						u64 value = ((u64)r[rn] << 32 | r[rd]) + (u64)((s64)half(r[rm], x) * half(r[rs], y));
						r[rd] = (u32)value;
						r[rn] = (u32)(value >> 32);
						from[rd] = s;
					}
					else
					{
						s64 product = op == 1 ? (s64)(s32)r[rm] * half(r[rs], y) >> 16 : (s64)half(r[rm], x) * half(r[rs], y);
						u32 value = (u32)product;
						if (op == 0 || (op == 1 && !x))
						{
							s64 sum = (s64)(s32)value + (s32)r[rd];
							if (sum != (s32)sum)
								q = true;
							value = (u32)sum;
						}
						r[rn] = value;
					}
					from[rn] = s;
					r[15] = next;
					return;
				}
				if ((w & 0x0FBF0FFF) == 0x010F0000) // MRS
				{
					r[rd] = (n ? 0x80000000u : 0) | (z ? 0x40000000u : 0) | (carry ? 0x20000000u : 0) | (v ? 0x10000000u : 0) | (q ? 0x08000000u : 0) | mode;
					from[rd] = Source();
					r[15] = next;
					return;
				}
				if ((w & 0x0FB0FFF0) == 0x0120F000) // MSR register
				{
					if (w >> 16 & 1)
						mode = r[rm] & 0xFF;
					if (w >> 19 & 1)
					{
						n = r[rm] >> 31;
						z = r[rm] >> 30 & 1;
						carry = r[rm] >> 29 & 1;
						v = r[rm] >> 28 & 1;
						q = r[rm] >> 27 & 1;
						flags = FLAGS_NONE;
					}
					r[15] = next;
					return;
				}
				return bad(w);
			}
			{
				bool out;
				bool by_register = w >> 4 & 1;
				u32 ahead = by_register ? 12 : 8;
				u32 value = reg(rm, ahead);
				int kind = w >> 5 & 3;
				u32 amount = by_register ? r[rs] & 0xFF : w >> 7 & 31;
				u32 b = shift_value(value, kind, amount, !by_register, out);
				Source b_from = rm == 15 ? Source() : shifted(from[rm], kind, !by_register && !amount && kind ? 32 : amount);
				r[15] = next;
				u32 a = rn == 15 ? at + ahead : r[rn];
				data(w >> 21 & 15, w >> 20 & 1, rd, a, rn == 15 ? Source() : from[rn], b, b_from, out);
				return;
			}
		case 1:
		{
			u32 amount = rs * 2, b = w & 0xFF;
			if (amount)
				b = b >> amount | b << (32 - amount);
			if ((w & 0x0FB0F000) == 0x0320F000) // MSR immediate
			{
				if (w >> 16 & 1)
					mode = b & 0xFF;
				r[15] = next;
				return;
			}
			if ((w & 0x01900000) == 0x01000000)
				return bad(w);
			r[15] = next;
			data(w >> 21 & 15, w >> 20 & 1, rd, rn == 15 ? at + 8 : r[rn], rn == 15 ? Source() : from[rn], b, Source(), amount ? b >> 31 : carry);
			return;
		}
		case 3:
			if (w >> 4 & 1)
				return bad(w);
			// fallthrough
		case 2:
		{
			u32 offset = w & 0xFFF;
			Source index_from;
			if (w >> 25 & 1)
			{
				bool out;
				offset = shift_value(reg(rm, 8), w >> 5 & 3, w >> 7 & 31, true, out);
				index_from = from[rm];
			}
			u32 base = reg(rn, 8), moved = w >> 23 & 1 ? base + offset : base - offset;
			u32 address = w >> 24 & 1 ? moved : base;
			int size = w >> 22 & 1 ? 1 : 4;
			Source base_from = rn == 15 ? Source() : from[rn];
			// A register offset may be the address, and the base the index.
			if (index_from && (w >> 5 & 0x7F) == 0 && !base_from)
			{
				if (!prepare(offset, index_from, address, size))
					return;
			}
			else if (!prepare(base, base_from, address, size))
				return;
			if (w >> 20 & 1)
			{
				Source s;
				u32 value = load(address, size, s);
				if (stopped)
					return;
				if (!(w >> 24 & 1) || w >> 21 & 1)
				{
					from[rn] = plus(from[rn], base, Source(), moved - base, false);
					r[rn] = moved;
				}
				r[15] = next;
				if (rd == 15)
					return branch_exchange(value, s);
				r[rd] = value;
				from[rd] = s;
			}
			else
			{
				u32 value = rd == 15 ? at + 12 : r[rd];
				store(address, size == 1 ? value & 0xFF : value, size, rd == 15 ? Source() : from[rd]);
				if (stopped)
					return;
				if (!(w >> 24 & 1) || w >> 21 & 1)
				{
					from[rn] = plus(from[rn], base, Source(), moved - base, false);
					r[rn] = moved;
				}
				r[15] = next;
			}
			return;
		}
		case 4:
		{
			u32 list = w & 0xFFFF, count = 0;
			for (int i = 0; i < 16; i++)
				count += list >> i & 1;
			if (!count || w >> 22 & 1)
				return bad(w);
			bool up = w >> 23 & 1, before = w >> 24 & 1, writeback = w >> 21 & 1, is_load = w >> 20 & 1;
			u32 base = r[rn], after = up ? base + 4 * count : base - 4 * count;
			u32 address = up ? base + (before ? 4 : 0) : after + (before ? 0 : 4);
			if (is_load && list >> rn & 1)
				writeback = false; // GCC and mwcc don't write such an instruction with writeback
			multiple(address, list, is_load, rn, after, writeback, false);
			if (!stopped && !(is_load && list >> 15))
				r[15] = next;
			return;
		}
		case 5:
		{
			u32 offset = (w & 0xFFFFFF) << 2;
			offset -= (offset & 0x2000000) << 1;
			bool link = w >> 24 & 1;
			if (link)
			{
				r[14] = next;
				from[14] = Source();
			}
			return go(at + 8 + offset, link, Source());
		}
		case 7:
			if (w >> 24 & 1) // SWI
			{
				trap(w & 0xFFFFFF);
				r[15] = next;
				return;
			}
			if (w >> 4 & 1) // MRC, MCR: the system control coprocessor
			{
				Event e;
				e.type = Event::TRAP;
				e.target = w & 0x0FFF0FFF;
				e.size = 1;
				e.known = true;
				e.words.push_back(w >> 20 & 1 ? 0 : r[rd]);
				e.memory = run.memory;
				e.at = at;
				add_event(e);
				if (w >> 20 & 1 && rd != 15)
				{
					u64 key = make_key(FROM_REGISTER, w & 0x0FFF0FFF, register_reads[w & 0x0FFF0FFF]++);
					r[rd] = c.value(key);
					from[rd] = Source();
				}
				r[15] = next;
				return;
			}
			return bad(w);
		default:
			return bad(w);
		}
	}

	void trap(u32 number)
	{
		if (native_test)
		{
			stopped = true;
			return;
		}
		Event e;
		e.type = Event::TRAP;
		e.target = number;
		e.size = 4;
		e.known = false;
		for (int i = 0; i < 4; i++)
			e.words.push_back(r[i]);
		e.memory = run.memory;
		e.at = at;
		add_event(e);
		calls++;
		for (int i = 0; i < 4; i++)
		{
			from[i] = Source();
			r[i] = i < 2 ? c.value(make_key(FROM_RESULT, i, calls)) : 0xDEAD0000 + i;
		}
	}

	void step_thumb()
	{
		at = r[15];
		u32 w = peek(at, 2);
		if (exploring && w >> 12 != 13)
			covered->insert(at << 1 | 1);
		u32 next = at + 2;
		int rd = w & 7, rs = w >> 3 & 7, rn = w >> 6 & 7, big = w >> 8 & 7;
		bool out;
		r[15] = next; // reads of the PC are worked out from `at`
		switch (w >> 11)
		{
		case 0: case 1: case 2: // LSL, LSR, ASR by a constant
		{
			u32 amount = w >> 6 & 31;
			u32 value = shift_value(r[rs], w >> 11, amount, true, out);
			data(13, true, rd, 0, Source(), value, shifted(from[rs], w >> 11, amount ? amount : w >> 11 ? 32 : 0), out);
			return;
		}
		case 3: // ADD, SUB
		{
			u32 b = w >> 10 & 1 ? rn : r[rn];
			data(w >> 9 & 1 ? 2 : 4, true, rd, r[rs], from[rs], b, w >> 10 & 1 ? Source() : from[rn], carry);
			return;
		}
		case 4: data(13, true, big, 0, Source(), w & 0xFF, Source(), carry); return;
		case 5: data(10, true, big, r[big], from[big], w & 0xFF, Source(), carry); return;
		case 6: data(4, true, big, r[big], from[big], w & 0xFF, Source(), carry); return;
		case 7: data(2, true, big, r[big], from[big], w & 0xFF, Source(), carry); return;
		case 8:
			if (!(w >> 10 & 1))
			{
				u32 a = r[rd], b = r[rs];
				Source af = from[rd], bf = from[rs];
				switch (w >> 6 & 15)
				{
				case 0: return data(0, true, rd, a, af, b, bf, carry);
				case 1: return data(1, true, rd, a, af, b, bf, carry);
				case 2: case 3: case 4: case 7: // LSL, LSR, ASR, ROR by a register
				{
					int kind = (w >> 6 & 15) == 7 ? 3 : (w >> 6 & 15) - 2;
					u32 value = shift_value(a, kind, b & 0xFF, false, out);
					return data(13, true, rd, 0, Source(), value, shifted(af, kind, b & 0xFF), out);
				}
				case 5: return data(5, true, rd, a, af, b, bf, carry);
				case 6: return data(6, true, rd, a, af, b, bf, carry);
				case 8: return data(8, true, rd, a, af, b, bf, carry);
				case 9: return data(3, true, rd, b, bf, 0, Source(), carry); // NEG
				case 10: return data(10, true, rd, a, af, b, bf, carry);
				case 11: return data(11, true, rd, a, af, b, bf, carry);
				case 12: return data(12, true, rd, a, af, b, bf, carry);
				case 13:
				{
					Source s = af ? af : bf;
					s.exact = false;
					r[rd] = a * b;
					from[rd] = s;
					set_nz(r[rd]);
					return remember(FLAGS_RESULT, r[rd], s, 0, Source());
				}
				case 14: return data(14, true, rd, a, af, b, bf, carry);
				default: return data(15, true, rd, 0, Source(), b, bf, carry);
				}
			}
			else
			{
				int high = (w >> 3 & 15), low = (w & 7) | (w >> 4 & 8);
				u32 b = high == 15 ? at + 4 : r[high], a = low == 15 ? at + 4 : r[low];
				Source bf = high == 15 ? Source() : from[high], af = low == 15 ? Source() : from[low];
				switch (w >> 8 & 3)
				{
				case 0:
				{
					u32 value = a + b;
					if (low == 15)
						return go(value | 1, false, Source());
					from[low] = plus(af, a, bf, b, false);
					r[low] = value;
					return;
				}
				case 1: return data(10, true, 0, a, af, b, bf, carry);
				case 2:
					if (low == 15)
						return go(b | 1, false, bf);
					r[low] = b;
					from[low] = bf;
					return;
				default:
				{
					bool link = w >> 7 & 1;
					if (link)
					{
						r[14] = next | 1;
						from[14] = Source();
					}
					return branch_exchange(b, bf, link);
				}
				}
			}
		case 9: // LDR from the PC
			r[big] = load((at + 4 & ~3u) + (w & 0xFF) * 4, 4, from[big]);
			return;
		case 10: case 11: // register offset
		{
			static const int sizes[8] = {4, 2, 1, 1, 4, 2, 1, 2};
			int op = w >> 9 & 7, size = sizes[op];
			u32 address = r[rs] + r[rn];
			bool swap = (!from[rs] || good_pointer(r[rs])) && from[rn] && !good_pointer(address);
			if (!prepare(swap ? r[rn] : r[rs], swap ? from[rn] : from[rs], address, size))
				return;
			if (op < 3)
				return store(address, size == 4 ? r[rd] : r[rd] & ((1u << 8 * size) - 1), size, from[rd]);
			Source s;
			u32 value = load(address, size, s);
			if (op == 3)
				value = (u32)(s32)(int8_t)value;
			else if (op == 7)
				value = (u32)(s32)(int16_t)value;
			r[rd] = value;
			from[rd] = s;
			return;
		}
		case 12: case 13: case 14: case 15: case 16: case 17: // constant offset
		{
			int size = w >> 11 < 14 ? 4 : w >> 11 < 16 ? 1 : 2;
			u32 address = r[rs] + (w >> 6 & 31) * size;
			if (!prepare(r[rs], from[rs], address, size))
				return;
			if (w >> 11 & 1)
			{
				Source s;
				u32 value = load(address, size, s);
				r[rd] = value;
				from[rd] = s;
			}
			else
				store(address, size == 4 ? r[rd] : r[rd] & ((1u << 8 * size) - 1), size, from[rd]);
			return;
		}
		case 18: store(r[13] + (w & 0xFF) * 4, r[big], 4, from[big]); return;
		case 19:
		{
			Source s;
			r[big] = load(r[13] + (w & 0xFF) * 4, 4, s);
			from[big] = s;
			return;
		}
		case 20: r[big] = (at + 4 & ~3u) + (w & 0xFF) * 4; from[big] = Source(); return;
		case 21: r[big] = r[13] + (w & 0xFF) * 4; from[big] = Source(); return;
		case 22: case 23:
			if ((w & 0xFF00) == 0xB000)
			{
				r[13] += w >> 7 & 1 ? 0u - (w & 0x7F) * 4 : (w & 0x7F) * 4;
				return;
			}
			if ((w & 0xF600) == 0xB400)
			{
				bool pop = w >> 11 & 1;
				u32 list = w & 0xFF, count = 0;
				if (w >> 8 & 1)
					list |= pop ? 0x8000 : 0x4000;
				for (int i = 0; i < 16; i++)
					count += list >> i & 1;
				u32 base = r[13];
				multiple(pop ? base : base - 4 * count, list, pop, 13, pop ? base + 4 * count : base - 4 * count, true, true);
				return;
			}
			return bad(w);
		case 24: case 25:
		{
			u32 list = w & 0xFF, count = 0;
			for (int i = 0; i < 8; i++)
				count += list >> i & 1;
			if (!count)
				return bad(w);
			bool is_load = w >> 11 & 1;
			multiple(r[big], list, is_load, big, r[big] + 4 * count, !(is_load && list >> big & 1), true);
			return;
		}
		case 26: case 27:
		{
			u32 cond = w >> 8 & 15;
			if (cond == 15)
			{
				if (exploring)
					covered->insert(at << 1 | 1);
				return trap(w & 0xFF);
			}
			if (cond == 14)
				return bad(w);
			bool taken = condition(cond);
			consider(at, taken);
			if (taken)
				go(at + 4 + (u32)((s32)(int8_t)(w & 0xFF) * 2) | 1, false, Source());
			return;
		}
		case 28:
		{
			u32 offset = (w & 0x7FF) << 1;
			offset -= (offset & 0x800) << 1;
			return go(at + 4 + offset | 1, false, Source());
		}
		case 30: // the first half of BL and BLX
		{
			u32 second = peek(next, 2);
			if (exploring)
				covered->insert(next << 1 | 1);
			u32 offset = (w & 0x7FF) << 12 | (second & 0x7FF) << 1;
			offset -= (offset & 0x400000) << 1;
			if (second >> 11 != 31 && second >> 11 != 29)
				return bad(w << 16 | second);
			u32 target = at + 4 + offset;
			r[14] = at + 4 | 1;
			from[14] = Source();
			return go(second >> 11 == 29 ? target & ~3u : target | 1, true, Source());
		}
		default: return bad(w);
		}
	}

	void loop(u32 entry)
	{
		thumb = entry & 1;
		r[15] = entry & ~1u;
		while (!stopped)
		{
			if (++run.steps > STEP_LIMIT * LONG * (original ? 1 : C_STEPS))
				return stop(STEPS, "too many instructions");
			if (thumb)
				step_thumb();
			else
				step_arm();
		}
	}

	void start(u32 entry)
	{
		for (int i = 0; i < 16; i++)
			r[i] = 0xBAD00000 + i;
		int word = 0;
		for (const Parameter &p : job.parameters)
		{
			int count = p.kind == KIND_RAW ? p.size : p.kind == KIND_DOUBLE_WORD ? 2 : 1;
			for (int i = 0; i < count; i++, word++)
				if (word < 4)
				{
					from[word].key = make_key(FROM_ARGUMENT, word, 0);
					from[word].exact = true;
					from[word].size = p.kind == KIND_U8 || p.kind == KIND_S8 ? 1 : p.kind == KIND_U16 || p.kind == KIND_S16 ? 2 : 4;
					r[word] = narrow(c.value(from[word].key), p.kind);
				}
				else if (p.kind >= KIND_U8 && p.kind <= KIND_S16)
				{
					// The caller widens what it stacks.
					u32 value = narrow(c.value(make_key(FROM_ARGUMENT, word, 0)), p.kind);
					for (int b = 0; b < 4; b++)
						poke(STACK_TOP + 4 * (word - 4) + b, (u8)(value >> 8 * b));
				}
		}
		r[13] = STACK_TOP;
		r[14] = RETURN_ADDRESS;
		loop(entry);
	}
};

// --------------------
// THE SEARCH AND THE COMPARISON
// --------------------

struct Verdict
{
	std::string status, detail;
	u32 cases = 0, executed = 0;
	u32 undefined = 0; // cases the C reads a variable it never set in, and the difference is that
	std::vector<u32> missed; // instructions of the original no case ran
};

static void apply_refit(Case &c, u64 key, u32 value, bool plain)
{
	c.words[key] = value;
	if (!plain && key >> 60 == FROM_MEMORY)
	{
		u64 fixed = key & ~(0xFFFFFFFull << 32);
		c.words.erase(key);
		c.words[fixed] = value;
		c.pointers.insert(fixed);
	}
}

// Run a side over a case, giving pointers to the words used as such until it goes through.
static bool settle(const Job &job, Case &c, bool original, Run &run, std::unordered_set<u32> &covered, std::vector<Flip> &flips, u64 &steps)
{
	for (int turn = 0; turn < REFITS; turn++)
	{
		run = Run();
		covered.clear();
		flips.clear();
		Machine m(job, c, original, run);
		m.exploring = true;
		m.covered = &covered;
		m.flips = &flips;
		m.start(original ? job.address | (job.code[0] & 1) : job.entry);
		steps += run.steps;
		if (run.ending != REFIT)
			return run.ending == ENDED;
		apply_refit(c, m.refit_key, m.refit_value, m.refit_plain);
	}
	return false;
}

// Whether every instruction of the original has run.
static bool all_run(const Job &job, const std::unordered_set<u32> &all)
{
	for (u32 word : job.code)
		if (!all.count((word & ~1u) << 1) && !all.count((word & ~1u) << 1 | 1))
			return false;
	return true;
}

static void explore(const Job &job, bool original, std::vector<Case> &kept, std::unordered_set<u32> &all, std::string &why)
{
	std::deque<Case> queue;
	for (u32 seed = 0; seed < 8; seed++)
	{
		Case c;
		c.seed = seed;
		c.limits = &job.limits;
		queue.push_back(c);
	}
	for (size_t i = 0; !original && i < kept.size() && i < 40; i++)
		queue.push_back(kept[i]);
	u64 steps = 0, budget = EXPLORE_STEPS;
	u32 runs = 0, round = 0;
	std::unordered_map<u32, u32> tried; // how often each side of a branch has been asked for
	while (runs < EXPLORE_RUNS)
	{
		// A branch on two values at once isn't solved from one case: it is looked for from other ones.
		if (queue.empty() || steps >= budget)
		{
			if (!original || kept.empty() || round == AGAIN_ROUNDS || (round && steps >= budget) || all_run(job, all))
				break;
			if (!round)
			{
				queue.clear();
				budget = steps + AGAIN_STEPS;
			}
			for (u32 i = 0; i < AGAIN_SEEDS; i++)
			{
				Case c;
				c.seed = AGAIN_SEED + round * AGAIN_SEEDS + i;
				c.limits = &job.limits;
				queue.push_back(c);
			}
			tried.clear();
			round++;
		}
		Case c = std::move(queue.front());
		queue.pop_front();
		runs++;
		Run run;
		std::unordered_set<u32> covered;
		std::vector<Flip> flips;
		bool good = settle(job, c, original, run, covered, flips, steps);
		if (!good && run.why.size() && why.empty())
			why = run.why;
		bool fresh = false;
		if (good)
			for (u32 edge : covered)
				fresh |= all.insert(edge).second;
		if (fresh)
			kept.push_back(c);
		// A run that didn't end still says which words its branches depend on.
		for (const Flip &f : flips)
		{
			u32 edge = f.at << 1 | (f.taken ? 1 : 0);
			if (all.count(edge) || tried[edge] >= 40)
				continue;
			tried[edge]++;
			Case child = c;
			child.words[f.key] = f.value;
			child.pointers.erase(f.key);
			queue.push_back(std::move(child));
		}
	}
}

// Cases at the limit of every comparison of a side, and one step to each side of it: a limit one off, or a < that
// had to be a <=, takes the same branches in every other case.
static void explore_limits(const Job &job, bool original, std::vector<Case> &cases, size_t found)
{
	std::unordered_map<u64, u32> tried;
	u64 steps = 0;
	for (size_t i = 0; i < found && steps < EXPLORE_STEPS; i++)
	{
		Case c = cases[i];
		Run run;
		std::unordered_set<u32> covered;
		std::vector<Flip> flips;
		settle(job, c, original, run, covered, flips, steps);
		for (const Flip &f : flips)
			if (f.edge >= 0 && tried[(u64)f.at << 3 | f.edge]++ < LIMIT_CASES)
			{
				Case child = c;
				child.words[f.key] = f.value;
				child.pointers.erase(f.key);
				cases.push_back(child);
			}
	}
}

static std::string hex(u32 value)
{
	char text[16];
	snprintf(text, sizeof text, "%08X", value);
	return text;
}

// A pointer to the C's own copy of a string is the original's string when they read the same.
static bool same_word(const Job &job, Machine &a, Machine &b, u32 x, u32 y, int depth = 0)
{
	if (x == y)
		return true;
	if (y < BLOB_BASE || y - BLOB_BASE >= job.blob.size() || !a.image(x))
		return false;
	for (auto &object : job.objects) // a table is the original's when they are equal to the table's end
		if (y >= object.first && y < object.first + object.second)
		{
			for (u32 left = object.first + object.second - y; left;)
			{
				u32 step = !((x | y) & 3) && left >= 4 ? 4 : 1;
				u32 p = a.peek(x, step), q = b.peek(y, step);
				if (p != q && (step < 4 || depth > 1 || !same_word(job, a, b, p, q, depth + 1)))
					return false;
				x += step;
				y += step;
				left -= step;
			}
			return true;
		}
	for (u32 i = 0; i < 256; i++)
	{
		u8 p = a.peek(x + i), q = b.peek(y + i);
		if (p != q)
			return false;
		if (!p && i)
			return true;
	}
	return true;
}

// The first word of memory two runs left different, or nothing.
static std::string compare_memory(const Job &job, Machine &ma, Machine &mb)
{
	std::vector<u32> places;
	for (Run *run : {&ma.run, &mb.run})
		for (auto &p : run->pages)
			places.push_back(p.first);
	std::sort(places.begin(), places.end());
	places.erase(std::unique(places.begin(), places.end()), places.end());
	for (u32 p : places)
		for (u32 i = 0; i < 1024; i += 4)
		{
			u32 address = p << 10 | i;
			if (Machine::in_stack(address))
				continue;
			u32 x = ma.peek(address, 4), y = mb.peek(address, 4);
			if (same_word(job, ma, mb, x, y))
				continue;
			bool same = true;
			for (int k = 0; k < 4; k++)
			{
				u8 p = (u8)(x >> 8 * k), q = (u8)(y >> 8 * k);
				same &= p == q || (ma.is_set(address + k) && mb.kept(address + k, p)) || (mb.is_set(address + k) && ma.kept(address + k, q));
			}
			if (!same)
				return "memory at " + hex(address) + " is " + hex(x) + " against " + hex(y);
		}
	return "";
}

// The same as the two runs were when the event numbered `event` came.
static std::string compare_memory_at(const Job &job, const Case &c, size_t event)
{
	Run a, b;
	Machine ma(job, c, true, a), mb(job, c, false, b);
	ma.limit = mb.limit = event + 1;
	ma.start(job.address | (job.code[0] & 1));
	mb.start(job.entry);
	return compare_memory(job, ma, mb);
}

// The first difference between two runs, or nothing.
static std::string compare(const Job &job, const Case &c, Run &a, Run &b)
{
	Run spare_a, spare_b;
	Machine ma(job, c, true, a), mb(job, c, false, b);
	if (b.ending != ENDED)
		return "the C doesn't end: " + b.why;
	size_t count = std::min(a.events.size(), b.events.size());
	int checked = 0;
	auto show = [](const Event &e) {
		return std::string(e.type == Event::CALL ? "call " : e.type == Event::READ ? "read " : e.type == Event::WRITE ? "write " : "trap ") + hex(e.target);
	};
	for (size_t i = 0; i < count; i++)
	{
		const Event &x = a.events[i], &y = b.events[i];
		std::string where = " (event " + std::to_string(i) + ", at " + hex(x.at) + ")";
		if (x.type != y.type || !(x.target == y.target || same_word(job, ma, mb, x.target, y.target)) || (x.type != Event::CALL && x.size != y.size))
			return show(x) + " against " + show(y) + where;
		if (x.known)
			for (size_t k = 0; k < x.words.size() && k < y.words.size(); k++)
				if (!(y.noted && k < 4 && !(y.passed >> 4 * k & 15)) && !same_word(job, ma, mb, x.words[k], y.words[k]))
					return show(x) + ": word " + std::to_string(k) + " is " + hex(x.words[k]) + " against " + hex(y.words[k]) + where;
		if (x.type == Event::CALL && x.open)
			for (int k = 0; k < 4; k++)
			{
				static const u8 kinds[4] = {KIND_WORD, KIND_WORD, KIND_U16, KIND_U8};
				u32 width = y.passed >> 4 * k & 15;
				if (width && !same_word(job, ma, mb, Machine::narrow(x.registers[k], kinds[width & 3]), Machine::narrow(y.registers[k], kinds[width & 3])))
					return show(x) + ": r" + std::to_string(k) + " is " + hex(x.registers[k]) + " against " + hex(y.registers[k]) + where;
			}
		for (size_t k = 0; k < x.locals.size() && k < y.locals.size(); k++)
			if (x.set[k] && y.set[k] && x.locals[k] != y.locals[k])
				return show(x) + ": byte " + std::to_string(k) + " of a local is " + hex(x.locals[k]) + " against " + hex(y.locals[k]) + where;
		if (x.memory != y.memory && (x.type == Event::CALL || x.type == Event::TRAP) && checked++ < 8)
		{
			std::string difference = compare_memory_at(job, c, i);
			if (!difference.empty())
				return difference + " before " + show(x) + where;
		}
	}
	if (a.events.size() != b.events.size())
	{
		bool more = a.events.size() > count;
		return (more ? "the C lacks " + show(a.events[count]) : "the C adds " + show(b.events[count])) + " (event " + std::to_string(count) + ")";
	}
	if (a.memory != b.memory)
	{
		std::string difference = compare_memory(job, ma, mb);
		if (!difference.empty())
			return difference;
	}
	u32 x = a.result[0], y = b.result[0];
	if (job.result != KIND_VOID && x >> 16 != 0xDEAD) // what a call leaves: the original returns nothing
	{
		x = Machine::narrow(x, job.result);
		y = Machine::narrow(y, job.result);
		if (!same_word(job, ma, mb, x, y) && !(Machine::in_stack(x) && Machine::in_stack(y)))
			return "returns " + hex(x) + " against " + hex(y);
		if (job.result == KIND_DOUBLE_WORD && a.result[1] != b.result[1])
			return "returns " + hex(a.result[1]) + " against " + hex(b.result[1]) + " in its high word";
	}
	return "";
}

// Whether two runs made the same calls, each function's in its own order, used the registers the same and left the
// same memory and result: only the order of calls to different functions, which C often leaves open, is another.
static bool same_but_order(const Job &job, const Case &c, const Run &a, const Run &b)
{
	if (a.events.size() != b.events.size())
		return false;
	Run x = a, y = b;
	for (Run *run : {&x, &y})
	{
		std::stable_sort(run->events.begin(), run->events.end(), [](const Event &p, const Event &q) {
			u32 m = p.type == Event::CALL ? p.target : 0, n = q.type == Event::CALL ? q.target : 0;
			return m < n;
		});
		for (Event &e : run->events)
			e.memory = 0;
	}
	return compare(job, c, x, y).empty();
}

// Whether the C's own result in a case depends on what a variable it never set holds.
static bool is_undefined(const Job &job, const Case &c, const Run &plain)
{
	if (job.unset.size() != 2)
		return false;
	Run runs[2];
	std::unique_ptr<Machine> machines[2];
	for (int i = 0; i < 2; i++)
	{
		machines[i].reset(new Machine(job.unset[i], c, false, runs[i]));
		machines[i]->start(job.unset[i].entry);
	}
	const Run &a = runs[0], &b = runs[1];
	auto same = [](u32 x, u32 y) {
		return x == y || (x >= BLOB_BASE && x < NATIVE_BASE && y >= BLOB_BASE && y < NATIVE_BASE) || (Machine::in_stack(x) && Machine::in_stack(y));
	};
	if (a.ending != b.ending || a.events.size() != b.events.size() || (job.result != KIND_VOID && !same(a.result[0], b.result[0])))
		return true;
	for (size_t i = 0; i < a.events.size(); i++)
	{
		const Event &x = a.events[i], &y = b.events[i];
		if (x.type != y.type || !same(x.target, y.target) || x.words.size() != y.words.size())
			return true;
		for (size_t k = 0; k < x.words.size(); k++)
			if (!same(x.words[k], y.words[k]))
				return true;
		// The filling itself is a write to every local: only the bytes the C as it is had written count.
		const std::vector<u8> *set = i < plain.events.size() ? &plain.events[i].set : nullptr;
		for (size_t k = 0; k < x.locals.size() && k < y.locals.size(); k++)
			if (set && k < set->size() && (*set)[k] && x.locals[k] != y.locals[k])
				return true;
		for (int k = 0; x.type == Event::CALL && x.open && k < 4; k++)
			if (x.passed >> 4 * k & 15 && !same(x.registers[k], y.registers[k]))
				return true;
	}
	for (auto &p : a.pages)
		for (u32 i = 0; i < 1024; i += 4)
		{
			u32 address = p.first << 10 | i;
			if (!Machine::in_stack(address) && !same(machines[0]->peek(address, 4), machines[1]->peek(address, 4)))
				return true;
		}
	return false;
}

// The variables each side uses in the first cases: lines of side, case, kind and size, address, value.
static std::string note_accesses(const Job &job)
{
	std::vector<Case> cases;
	std::unordered_set<u32> all;
	std::string why, text;
	explore(job, true, cases, all, why);
	for (size_t i = 0; i < cases.size() && i < (size_t)NOTED_CASES; i++)
		for (bool original : {true, false})
		{
			std::vector<std::string> notes;
			Run run;
			Machine m(job, cases[i], original, run);
			m.accesses = &notes;
			m.start(original ? job.address | (job.code[0] & 1) : job.entry);
			m.note('v', run.result[0], 0, 0);
			std::unordered_set<std::string> seen;
			for (const std::string &note : notes)
				if (seen.insert(note).second)
					text += std::string(original ? "o" : "c") + " " + std::to_string(i) + " " + note + ";";
		}
	return text;
}

// Whether the first cases, before any search for more, already tell the two apart.
static bool differs_at_once(const Job &job)
{
	for (u32 seed = 0; seed < 4; seed++)
	{
		Case c;
		c.seed = seed;
		c.limits = &job.limits;
		Run a, b;
		std::unordered_set<u32> covered;
		std::vector<Flip> flips;
		u64 steps = 0;
		if (!settle(job, c, true, a, covered, flips, steps) || !settle(job, c, false, b, covered, flips, steps)
		    || !settle(job, c, true, a, covered, flips, steps))
			continue;
		if (!compare(job, c, a, b).empty() && !is_undefined(job, c, b) && !same_but_order(job, c, a, b))
			return true;
	}
	return false;
}

static const bool tracing = getenv("EQUIV_TRACE") != nullptr; // write how every case went

static Verdict check_once(const Job &job)
{
	Verdict verdict;
	std::vector<Case> cases;
	std::unordered_set<u32> all, all_c;
	std::string why;
	explore(job, true, cases, all, why);
	for (u32 word : job.code)
	{
		u32 address = word & ~1u;
		if (all.count(address << 1) || all.count(address << 1 | 1))
			verdict.executed++;
		else
			verdict.missed.push_back(address);
	}
	if (cases.empty())
	{
		verdict.status = "no case";
		verdict.detail = why;
		return verdict;
	}
	if (job.blob.empty())
	{
		verdict.status = "no C";
		verdict.cases = (u32)cases.size();
		return verdict;
	}
	size_t found = cases.size();
	explore(job, false, cases, all_c, why);
	size_t searched = std::min<size_t>(cases.size(), 200);
	explore_limits(job, true, cases, searched);
	explore_limits(job, false, cases, searched);
	for (size_t i = 0; i < searched; i++)
	{
		Case c = cases[i];
		c.changing = true;
		cases.push_back(c);
	}
	for (int i = 0; i < EXTRA_CASES; i++)
	{
		Case c = cases[i % found];
		c.seed = 100 + i;
		cases.push_back(c);
	}
	// The same path with other values in everything the path doesn't depend on.
	for (size_t i = 0; i < found && i < OTHER_VALUES_OF; i++)
	{
		Case kept = cases[i];
		Run run;
		std::unordered_set<u32> covered;
		std::vector<Flip> flips;
		u64 spent = 0;
		settle(job, kept, true, run, covered, flips, spent);
		Case path = kept;
		for (const Flip &f : flips) // the words its branches depend on keep their values
			path.words[f.key] = kept.value(f.key);
		for (u32 k = 0; k < OTHER_VALUES; k++)
		{
			path.seed = 200 + (u32)i * OTHER_VALUES + k;
			cases.push_back(path);
		}
	}
	u64 steps = 0;
	bool shown = false, reordered = false;
	for (Case &c : cases)
	{
		Run a, b;
		std::unordered_set<u32> covered;
		std::vector<Flip> flips;
		bool good = false;
		for (int turn = 0; turn < REFITS && settle(job, c, true, a, covered, flips, steps); turn++)
		{
			b = Run();
			Machine m(job, c, false, b);
			m.start(job.entry);
			good = b.ending != REFIT;
			if (good)
				break;
			apply_refit(c, m.refit_key, m.refit_value, m.refit_plain);
		}
		// Each compiler reads a packed pair or a copied struct in its own widths: an odd address, which the game
		// never has there, is no case for either.
		if (tracing)
			fprintf(stderr, "case %d seed %u changing %d good %d endings %d %d results %08X %08X memory %016llX %016llX words %zu steps %u %s | %s\n", (int)(&c - &cases[0]), c.seed, c.changing,
			        good, a.ending, b.ending, a.result[0], b.result[0], (unsigned long long)a.memory, (unsigned long long)b.memory, c.words.size(), (unsigned)a.steps, a.why.c_str(), b.why.c_str());
		if (!good || b.ending == MISALIGNED)
			continue;
		verdict.cases++;
		shown |= !a.events.empty() || a.memory || job.result != KIND_VOID;
		std::string difference = compare(job, c, a, b);
		if (!difference.empty() && is_undefined(job, c, b))
		{
			verdict.undefined++;
			continue;
		}
		if (!difference.empty() && same_but_order(job, c, a, b))
		{
			if (!reordered)
				verdict.detail = "calls in another order: " + difference;
			reordered = true;
			continue;
		}
		if (!difference.empty())
		{
			verdict.status = "differs";
			verdict.detail = difference + "; case " + std::to_string(&c - &cases[0]) + " seed " + std::to_string(c.seed) + (c.changing ? " changing" : "");
			return verdict;
		}
	}
	verdict.status = !verdict.cases || verdict.undefined == verdict.cases ? "no case" : reordered ? "same but order"
	                 : shown || job.code.size() <= 1 ? "same" : "nothing to compare";
	return verdict;
}

// --------------------
// FILES
// --------------------

struct Reader
{
	std::vector<u8> data;
	size_t at = 0;
	u32 word()
	{
		u32 value;
		if (at + 4 > data.size())
			fprintf(stderr, "the job file ends early\n"), exit(2);
		memcpy(&value, &data[at], 4);
		at += 4;
		return value;
	}
	u8 byte()
	{
		if (at >= data.size())
			fprintf(stderr, "the job file ends early\n"), exit(2);
		return data[at++];
	}
	std::vector<u8> bytes(u32 count)
	{
		if (at + count > data.size())
			fprintf(stderr, "the job file ends early\n"), exit(2);
		std::vector<u8> result(data.begin() + at, data.begin() + at + count);
		at += count;
		return result;
	}
	std::vector<Parameter> parameters()
	{
		std::vector<Parameter> result(byte());
		for (Parameter &p : result)
		{
			p.kind = byte();
			p.constant = byte();
			p.size = byte();
			p.size |= (u16)byte() << 8;
		}
		return result;
	}
};

static bool read_file(const char *path, std::vector<u8> &data)
{
	FILE *file = fopen(path, "rb");
	if (!file)
		return false;
	fseek(file, 0, SEEK_END);
	data.resize(ftell(file));
	fseek(file, 0, SEEK_SET);
	size_t count = data.empty() ? 0 : fread(data.data(), 1, data.size(), file);
	fclose(file);
	return count == data.size();
}

// The interpreter's own test: the program ends with a SWI; its registers and flags are printed after it.
static int cpu_test(const char *path)
{
	Job job;
	Case c;
	Run run;
	modules.push_back({0x02000000, 0x02400000, {}});
	prototypes.resize(1);
	if (!read_file(path, job.blob))
		return 2;
	job.module = 0;
	job.address = job.end = 0;
	Machine m(job, c, false, run);
	m.native_test = true;
	for (int i = 0; i < 16; i++)
		m.r[i] = 0;
	u32 at = 0;
	// Tests one after another: each a length in bytes, the state it starts with, and its code.
	while (at + 4 <= job.blob.size())
	{
		u32 header[20];
		memcpy(header, &job.blob[at], sizeof header);
		u32 size = header[0];
		run = Run();
		m.stopped = false;
		m.stored.clear();
		for (int i = 0; i < 15; i++)
			m.r[i] = header[2 + i];
		u32 state = header[17];
		m.n = state >> 31;
		m.z = state >> 30 & 1;
		m.carry = state >> 29 & 1;
		m.v = state >> 28 & 1;
		m.q = false;
		m.loop(BLOB_BASE + at + (u32)sizeof header + (header[1] & 1));
		for (int i = 0; i < 15; i++)
			printf("%08X ", m.r[i]);
		printf("%d%d%d%d%d %d", m.n, m.z, m.carry, m.v, m.q, (int)run.ending);
		u32 sum = 0;
		for (u32 i = 0; i < 64; i++)
			sum = sum * 31 + m.peek(0x02100000 + 4 * i - 128, 4);
		printf(" %08X\n", sum);
		at += (u32)sizeof header + size;
	}
	return 0;
}

// Check a job; when the two sides call different functions, which is what a function one compiler puts in place
// looks like, those functions are run in place on both sides and it is checked again.
static Verdict check(const Job &given)
{
	Verdict verdict = check_once(given);
	if (verdict.status != "differs")
		return verdict;
	Job job = given;
	for (int turn = 0; turn < OPENED; turn++)
	{
		size_t before = job.open.size();
		size_t from = verdict.detail.find("call ");
		if (from != 0 && verdict.detail.compare(0, 11, "the C lacks") && verdict.detail.compare(0, 10, "the C adds"))
			break;
		for (; from != std::string::npos; from = verdict.detail.find("call ", from + 5))
		{
			u32 address = (u32)strtoul(verdict.detail.c_str() + from + 5, nullptr, 16) & ~1u;
			bool only = verdict.detail.find(" against call ") != std::string::npos || !verdict.detail.compare(0, 5, "the C");
			if (only && address < NOWHERE_LOW && address != job.address)
				job.open.insert(address);
		}
		if (job.open.size() == before)
			break;
		for (Job &other : job.unset)
			other.open = job.open;
		Verdict again = check_once(job);
		if (again.status != "differs")
			return again;
		verdict = again;
	}
	return verdict;
}

int main(int count, char **arguments)
{
	if (count == 3 && !strcmp(arguments[1], "--cpu"))
		return cpu_test(arguments[2]);
	Reader in;
	if (count < 3 || !read_file(arguments[1], in.data))
	{
		fprintf(stderr, "usage: engine JOBS OUTPUT [threads]\n");
		return 2;
	}
	if (in.word() != 0x31565145)
	{
		fprintf(stderr, "not a job file\n");
		return 2;
	}
	modules.resize(in.word());
	prototypes.resize(modules.size());
	for (Module &m : modules)
	{
		m.base = in.word();
		m.bss_end = in.word();
		m.data = in.bytes(in.word());
	}
	for (u32 left = in.word(); left; left--)
	{
		Prototype p;
		p.address = in.word();
		p.end = in.word();
		p.module = in.byte();
		p.result = in.byte();
		p.variadic = in.byte();
		p.real = in.byte();
		p.parameters = in.parameters();
		prototypes[p.module][p.address & ~1u] = p;
	}
	jobs.resize(in.word());
	for (Job &job : jobs)
	{
		std::vector<u8> name = in.bytes(in.word());
		job.name.assign(name.begin(), name.end());
		job.address = in.word();
		job.end = in.word();
		job.entry = in.word();
		job.module = in.byte();
		job.result = in.byte();
		job.parameters = in.parameters();
		u32 number = 0;
		for (const Parameter &p : job.parameters)
		{
			if (p.kind <= KIND_S16 && p.size)
				job.limits[make_key(FROM_ARGUMENT, number, 0)] = p.size;
			number += p.kind == KIND_RAW ? p.size : p.kind == KIND_DOUBLE_WORD ? 2 : 1;
		}
		job.blob = in.bytes(in.word());
		job.code.resize(in.word());
		for (u32 &address : job.code)
			address = in.word();
		for (u32 left = in.word(); left; left--)
		{
			u32 address = in.word();
			job.calls[address] = in.word();
		}
		for (u32 left = in.word(); left; left--)
		{
			u32 address = in.word();
			job.objects.push_back({address, in.word()});
		}
		for (u32 left = in.word(); left; left--)
		{
			Job other = job;
			other.unset.clear();
			other.entry = in.word();
			other.blob = in.bytes(in.word());
			for (u32 count = in.word(); count; count--)
			{
				u32 address = in.word();
				other.calls[address] = in.word();
			}
			job.unset.push_back(std::move(other));
		}
	}
	std::vector<Verdict> verdicts(jobs.size());
	std::atomic<size_t> following(0);
	std::vector<std::thread> threads;
	int workers = count > 3 ? atoi(arguments[3]) : 16;
	bool quick = count > 4 && !strcmp(arguments[4], "quick"); // only whether they are the same
	bool noting = count > 4 && !strcmp(arguments[4], "accesses");
	for (int i = 0; i < workers; i++)
		threads.emplace_back([&] {
			for (size_t k; (k = following++) < jobs.size();)
				if (noting)
					verdicts[k].detail = note_accesses(jobs[k]);
				else if (jobs[k].code.empty() || (quick && differs_at_once(jobs[k])))
					verdicts[k].status = "differs";
				else
					verdicts[k] = check(jobs[k]);
		});
	for (std::thread &t : threads)
		t.join();
	FILE *out = fopen(arguments[2], "wb");
	if (!out)
		return 2;
	for (size_t i = 0; i < jobs.size(); i++)
	{
		const Verdict &v = verdicts[i];
		fprintf(out, "%s\t%s\t%u\t%u\t%u\t%s\t", jobs[i].name.c_str(), v.status.c_str(), v.cases, v.executed, (u32)jobs[i].code.size(), v.detail.c_str());
		for (size_t k = 0; k < v.missed.size(); k++)
			fprintf(out, "%s%X", k ? " " : "", v.missed[k]);
		fprintf(out, "\n");
	}
	fclose(out);
	return 0;
}
