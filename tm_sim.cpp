// Interactive Deterministic Turing Machine Simulator (educational)
// Build: g++ -std=c++17 -O2 -Wall -o tm_sim tm_sim.cpp
// Run:   ./tm_sim
//
// The machines here are single-tape DTMs that recognise regular languages.
// Each is defined purely by a transition table: (state, read) -> (state, write, move).

#include <iostream>
#include <iomanip>
#include <map>
#include <string>
#include <vector>
#include <utility>
#include <stdexcept>
#include <algorithm>

using namespace std;

// ---------- Operational limits (also shown to the user) ----------
constexpr size_t TAPE_SIZE      = 64;    // total tape cells
constexpr size_t MAX_INPUT_LEN  = 40;    // longest input string allowed
constexpr size_t MAX_STEPS      = 1000;  // hard step cap (loop protection)
constexpr char   BLANK          = '_';
constexpr size_t INPUT_OFFSET   = 1;     // cell 0 stays blank; input begins at cell 1

struct Rule {
    string from;
    char   read;
    string to;
    char   write;
    char   move;   // 'L', 'R', or 'S' (stay)
};

struct Machine {
    string name;
    string description;
    string alphabet;            // legal input symbols (blank is NOT legal input)
    string start, accept, reject;
    vector<Rule> rules;
    map<pair<string,char>, size_t> index;   // (state,symbol) -> rule number

    // Build the lookup table; reject any duplicate key, which would make the
    // machine non-deterministic.
    void build() {
        index.clear();
        for (size_t i = 0; i < rules.size(); ++i) {
            auto key = make_pair(rules[i].from, rules[i].read);
            if (index.count(key))
                throw runtime_error("Non-deterministic table: duplicate rule for (" +
                                    key.first + ", " + key.second + ")");
            index[key] = i;
        }
    }
    const Rule* find(const string& st, char sym) const {
        auto it = index.find(make_pair(st, sym));
        return it == index.end() ? nullptr : &rules[it->second];
    }
};

// ---------- Machine definitions ----------
vector<Machine> makeMachines() {
    vector<Machine> ms;

    {   // 1. a*b*   (a^n b^m)
        Machine m;
        m.name = "a^n b^m";
        m.description = "Accepts strings of zero or more a's followed by zero or more b's (regex: a*b*).";
        m.alphabet = "ab";
        m.start = "q0"; m.accept = "qA"; m.reject = "qR";
        m.rules = {
            {"q0",'a',"q0",'a','R'},
            {"q0",'b',"q1",'b','R'},
            {"q0",BLANK,"qA",BLANK,'S'},
            {"q1",'b',"q1",'b','R'},
            {"q1",'a',"qR",'a','S'},
            {"q1",BLANK,"qA",BLANK,'S'},
        };
        ms.push_back(m);
    }
    {   // 2. even number of 1s
        Machine m;
        m.name = "Even parity";
        m.description = "Accepts binary strings containing an even number of 1s (regex: (0*10*1)*0*).";
        m.alphabet = "01";
        m.start = "qEven"; m.accept = "qA"; m.reject = "qR";
        m.rules = {
            {"qEven",'0',"qEven",'0','R'},
            {"qEven",'1',"qOdd", '1','R'},
            {"qEven",BLANK,"qA", BLANK,'S'},
            {"qOdd", '0',"qOdd", '0','R'},
            {"qOdd", '1',"qEven",'1','R'},
            {"qOdd", BLANK,"qR", BLANK,'S'},
        };
        ms.push_back(m);
    }
    {   // 3. (a|b)*abb
        Machine m;
        m.name = "Ends in abb";
        m.description = "Accepts strings over {a,b} that end with the token 'abb' (regex: (a|b)*abb).";
        m.alphabet = "ab";
        m.start = "s0"; m.accept = "qA"; m.reject = "qR";
        m.rules = {
            {"s0",'a',"s1",'a','R'}, {"s0",'b',"s0",'b','R'}, {"s0",BLANK,"qR",BLANK,'S'},
            {"s1",'a',"s1",'a','R'}, {"s1",'b',"s2",'b','R'}, {"s1",BLANK,"qR",BLANK,'S'},
            {"s2",'a',"s1",'a','R'}, {"s2",'b',"s3",'b','R'}, {"s2",BLANK,"qR",BLANK,'S'},
            {"s3",'a',"s1",'a','R'}, {"s3",'b',"s0",'b','R'}, {"s3",BLANK,"qA",BLANK,'S'},
        };
        ms.push_back(m);
    }
    for (auto& m : ms) m.build();
    return ms;
}

// ---------- Runtime configuration ----------
enum class Status { Running, Accepted, Rejected };

struct Sim {
    const Machine* m = nullptr;
    vector<char> tape;
    size_t head = 0;
    string state;
    size_t steps = 0;
    Status status = Status::Running;
    string haltReason;
    const Rule* lastRule = nullptr;
    string input;

    void load(const Machine& mach, const string& in) {
        m = &mach;
        input = in;
        tape.assign(TAPE_SIZE, BLANK);
        for (size_t i = 0; i < in.size(); ++i) tape[INPUT_OFFSET + i] = in[i];
        head = INPUT_OFFSET;
        state = mach.start;
        steps = 0;
        status = Status::Running;
        haltReason.clear();
        lastRule = nullptr;
    }
    bool halted() const { return status != Status::Running; }

    void step() {
        if (halted()) return;
        if (steps >= MAX_STEPS) {
            status = Status::Rejected;
            haltReason = "step limit (" + to_string(MAX_STEPS) + ") reached";
            return;
        }
        const Rule* r = m->find(state, tape[head]);
        if (!r) {
            status = Status::Rejected;
            haltReason = string("no transition defined for (") + state + ", " + tape[head] + ")";
            lastRule = nullptr;
            return;
        }
        lastRule = r;
        tape[head] = r->write;
        state = r->to;
        ++steps;
        if (r->move == 'R') {
            if (head + 1 >= TAPE_SIZE) { status = Status::Rejected; haltReason = "head ran off right edge of tape"; return; }
            ++head;
        } else if (r->move == 'L') {
            if (head == 0) { status = Status::Rejected; haltReason = "head ran off left edge of tape"; return; }
            --head;
        }
        if (state == m->accept) { status = Status::Accepted; haltReason = "reached accept state"; }
        else if (state == m->reject) { status = Status::Rejected; haltReason = "reached reject state"; }
    }
};

// ---------- Display ----------
string ruleStr(const Rule& r) {
    return "δ(" + r.from + ", " + r.read + ") = (" + r.to + ", " + r.write + ", " + r.move + ")";
}

void showConfig(const Sim& s) {
    // Show only the useful window of the tape: input + a few blanks.
    size_t shown = min(TAPE_SIZE, INPUT_OFFSET + s.input.size() + 4);
    shown = max(shown, s.head + 2 > TAPE_SIZE ? TAPE_SIZE : s.head + 2);
    cout << "\n  Step " << s.steps << "   State: " << s.state << "\n";
    cout << "  idx  ";
    for (size_t i = 0; i < shown; ++i) cout << setw(3) << i % 100;
    cout << "\n  tape ";
    cout << " ";
    for (size_t i = 0; i < shown; ++i) cout << " " << s.tape[i] << " ";
    cout << "\n       ";
    for (size_t i = 0; i < shown; ++i) cout << (i == s.head ? " ^ " : "   ");
    cout << "  <- head at cell " << s.head << "\n";
    if (s.lastRule) cout << "  Last rule applied: " << ruleStr(*s.lastRule) << "\n";
    else if (!s.halted()) {
        const Rule* next = s.m->find(s.state, s.tape[s.head]);
        cout << "  Last rule applied: (none yet)\n";
        (void)next;
    }
    if (!s.halted()) {
        const Rule* next = s.m->find(s.state, s.tape[s.head]);
        cout << "  Next rule:         " << (next ? ruleStr(*next) : "(none -> implicit reject)") << "\n";
    }
}

void showResult(const Sim& s) {
    cout << "\n  ==> " << (s.status == Status::Accepted ? "ACCEPTED" : "REJECTED")
         << "  (" << s.haltReason << ", " << s.steps << " steps)\n";
}

void showTable(const Machine& m) {
    cout << "\n  Machine: " << m.name << "\n  " << m.description << "\n";
    cout << "  Start: " << m.start << "   Accept: " << m.accept << "   Reject: " << m.reject << "\n";
    cout << "  Transition table  (state, read) -> (next state, write, move)\n";
    for (const auto& r : m.rules)
        cout << "    " << setw(7) << left << r.from << " " << r.read << "  ->  "
             << setw(7) << r.to << " " << r.write << "  " << r.move << right << "\n";
    cout << "  Any (state, symbol) pair not listed halts the machine in REJECT.\n";
}

void showLimits() {
    cout << R"(
  LIMITATIONS
   - Tape: fixed at )" << TAPE_SIZE << R"( cells (not infinite). Cell 0 is blank, input starts at cell 1.
     Moving the head past either end rejects with a boundary error.
   - Input length: 0 to )" << MAX_INPUT_LEN << R"( symbols.
   - Alphabet: only the input symbols of the selected machine; '_' is the blank
     and cannot be typed as input.
   - Determinism: exactly one rule per (state, symbol). The loader rejects
     duplicate keys, so non-deterministic transitions are not supported.
   - Step cap: )" << MAX_STEPS << R"( steps; exceeding it forces a reject (infinite-loop guard).
   - Scope: built-in machines recognise regular languages only. They never
     move left, so they are DFAs in TM form (the model itself supports L/R/S).
)";
}

void showHelp() {
    cout << R"(
  Commands:
    s / <Enter>  step one transition      r  run to completion (trace)
    t  show transition table              l  show limitations
    n  new input string                   m  choose another machine
    x  reset to initial configuration     h  help        q  quit
)";
}

// ---------- Input handling ----------
bool validate(const Machine& m, const string& in, string& err) {
    if (in.size() > MAX_INPUT_LEN) { err = "string too long (max " + to_string(MAX_INPUT_LEN) + ")"; return false; }
    for (char c : in)
        if (m.alphabet.find(c) == string::npos) {
            err = string("illegal symbol '") + c + "' (allowed: " + m.alphabet + ")";
            return false;
        }
    return true;
}

bool readLine(const string& prompt, string& out) {
    cout << prompt << flush;
    if (!getline(cin, out)) return false;
    // trim whitespace
    size_t a = out.find_first_not_of(" \t\r"), b = out.find_last_not_of(" \t\r");
    out = (a == string::npos) ? "" : out.substr(a, b - a + 1);
    return true;
}

bool chooseMachine(const vector<Machine>& ms, size_t& sel) {
    cout << "\n  Available machines:\n";
    for (size_t i = 0; i < ms.size(); ++i)
        cout << "    " << i + 1 << ") " << ms[i].name << " - " << ms[i].description << "\n";
    string line;
    while (true) {
        if (!readLine("  Select machine [1-" + to_string(ms.size()) + "]: ", line)) return false;
        try {
            size_t k = stoul(line);
            if (k >= 1 && k <= ms.size()) { sel = k - 1; return true; }
        } catch (...) {}
        cout << "  Invalid choice.\n";
    }
}

bool chooseInput(const Machine& m, string& in) {
    cout << "\n  Input rules for '" << m.name << "':\n"
         << "    Allowed symbols : " << m.alphabet << "   (blank '_' is not typeable)\n"
         << "    Length          : 0.." << MAX_INPUT_LEN << " (empty line = empty string)\n"
         << "    Initial config  : state " << m.start << ", head on first input cell (cell " << INPUT_OFFSET << ")\n";
    string err;
    while (true) {
        if (!readLine("  Enter test string: ", in)) return false;
        if (validate(m, in, err)) return true;
        cout << "  Invalid input: " << err << "\n";
    }
}

int main() {
    vector<Machine> machines;
    try { machines = makeMachines(); }
    catch (const exception& e) { cerr << "Fatal: " << e.what() << "\n"; return 1; }

    cout << "=== Turing Machine Simulator (deterministic, single tape) ===\n";
    showLimits();

    size_t sel = 0;
    string input;
    if (!chooseMachine(machines, sel)) return 0;
    if (!chooseInput(machines[sel], input)) return 0;

    Sim sim;
    sim.load(machines[sel], input);
    showTable(machines[sel]);
    showHelp();
    showConfig(sim);

    string cmd;
    while (readLine("\n  [s]tep [r]un [t]able [n]ew [m]achine [x]reset [h]elp [q]uit > ", cmd)) {
        if (cmd.empty() || cmd == "s") {
            if (sim.halted()) { showResult(sim); continue; }
            sim.step();
            showConfig(sim);
            if (sim.halted()) showResult(sim);
        } else if (cmd == "r") {
            if (sim.halted()) { showResult(sim); continue; }
            while (!sim.halted()) {
                sim.step();
                cout << "  step " << setw(4) << sim.steps << " | " << setw(7) << left << sim.state << right
                     << " | head " << setw(2) << sim.head << " | ";
                if (sim.lastRule) cout << ruleStr(*sim.lastRule);
                cout << "\n";
            }
            showConfig(sim);
            showResult(sim);
        } else if (cmd == "t") showTable(*sim.m);
        else if (cmd == "l") showLimits();
        else if (cmd == "h") showHelp();
        else if (cmd == "x") { sim.load(*sim.m, sim.input); showConfig(sim); }
        else if (cmd == "n") {
            if (!chooseInput(*sim.m, input)) break;
            sim.load(*sim.m, input); showConfig(sim);
        } else if (cmd == "m") {
            if (!chooseMachine(machines, sel)) break;
            if (!chooseInput(machines[sel], input)) break;
            sim.load(machines[sel], input);
            showTable(machines[sel]);
            showConfig(sim);
        } else if (cmd == "q") break;
        else cout << "  Unknown command. Type h for help.\n";
    }
    cout << "\nGoodbye.\n";
    return 0;
}
