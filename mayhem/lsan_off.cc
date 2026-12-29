// Leak detection is off by default for this fleet; ASan and UBSan stay fully active.
extern "C" int __lsan_is_turned_off() { return 1; }
