extern "C" const char *__lsan_default_suppressions() {
  return "leak:libnvidia-glcore\n";
}
