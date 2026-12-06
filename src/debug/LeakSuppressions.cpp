extern "C" const char *__lsan_default_suppressions() {
  return "leak:libnvidia-glcore\n";
}

extern "C" const char *__lsan_default_options() {
  return "print_suppressions=0";
}
