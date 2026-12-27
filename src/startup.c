// El arranque de TinyUSB salta directo a main() sin ejecutar los constructores
// globales de C++. Esta función los ejecuta antes.

typedef void (*constructor_t)(void);
extern constructor_t __init_array_start[];
extern constructor_t __init_array_end[];

int main(void);
void app_start(void);

void app_start(void) {
  for (constructor_t* constructor = __init_array_start; constructor < __init_array_end; ++constructor) {
    (*constructor)();
  }
  main();
  while (1) {}
}
