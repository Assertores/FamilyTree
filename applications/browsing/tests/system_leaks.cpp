// Leaks of system libraries that the leak check at the end of the tests of the window ignores; the
// leaks of our own code are still reported. fontconfig keeps what it prepared for a fallback font
// until the program ends, e.g. for "♪" and "▶", which some default fonts lack. The drivers of
// NVIDIA keep what they allocated when the multimedia backend of Qt looks for hardware to decode
// with, which it does whenever it is loaded.

#ifndef _WIN32
// The name and the linkage are those LeakSanitizer looks for.
// NOLINTBEGIN(bugprone-reserved-identifier,cert-dcl37-c,cert-dcl51-cpp,readability-identifier-naming,misc-use-internal-linkage)
extern "C" const char*
__lsan_default_suppressions() {
	return "leak:libfontconfig\n"
		   "leak:libcuda\n"
		   "leak:libnvidia-\n";
}
// NOLINTEND(bugprone-reserved-identifier,cert-dcl37-c,cert-dcl51-cpp,readability-identifier-naming,misc-use-internal-linkage)
#endif
