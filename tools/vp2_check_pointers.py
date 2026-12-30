"""Were the arguments that a routine reads given in every call through a pointer that was played?

The plain C++ passes a method only the registers that the converter found to be arguments. The proof compares what is passed, and does
not see what is missing; this does, for the calls that happened: VP2S_DECOMP_POINTERS=FILE notes them. It also tells the routines called
that are not among those listed for the call (vp2_clean_call_classes.txt): the class named there is wrong.

    vp2_check_pointers.py CALLERS.pickle FILE...

CALLERS.pickle is the converter's --cache. A register that nothing had been put in either is told by the list too: each line has to be
looked at in the draft of the caller.
"""
import collections, pickle, sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import vp2_decomp_clean as clean

sys.modules['__main__'].Callers = clean.Callers


def main():
    with open(sys.argv[1], 'rb') as f:
        pickle.load(f)
        callers = pickle.load(f)
    lists = collections.defaultdict(set)
    for (_, back), ids in callers.reach.items():
        lists[back] |= {a for _, a in ids}
    seen, missing, unknown = set(), collections.defaultdict(set), set()
    for path in sys.argv[2:]:
        seen |= set(Path(path).read_text(encoding='utf-8').splitlines())
    for line in seen:
        site, name, target, ints, floats = line.split()
        site, target, ints, floats = (int(x, 16) for x in (site, target, ints, floats))
        module = name.split('::')[0]
        if site in lists and target not in lists[site]:
            print(f'{site:x} {name}: not in the list of the call')
        reads = callers.need.get((module, target))
        if reads is None:
            unknown.add(name)
            continue
        for reg in reads & clean.ARGUMENTS:
            if not (floats >> int(reg[1:]) & 1 if reg[0] == 'f' else ints >> clean.NUMBER[reg] & 1):
                missing[site, name].add(reg)
    print(f'{len(seen)} calls, {len({x.split()[0] for x in seen})} places, {len(unknown)} routines not known; missing in {len(missing)}')
    for (site, name), regs in sorted(missing.items()):
        print(f'{site:x} {name} {" ".join(sorted(regs))}')


if __name__ == '__main__':
    main()
