static int tres(int x) { return x * 3; }
int entrada(int x) __attribute__((section(".text.0"))); int entrada(int x) { return tres(x) + 100; }
