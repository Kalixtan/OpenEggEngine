# String methods

The GameMonkey string library is registered at startup. The methods previously
listed as missing are present in the bundled library.

41 retail comparisons pass, covering each of those methods and several
boundary cases. `Compare` and `CompareNoCase` now return -1, 0, or 1 like
the tested PS3 cases. These checks do not establish parity for every input;
locale, malformed arguments, and additional path cases need more coverage.
