#include <stdio.h>

void test_init_scene(void);
void test_load_valid_Scene(void);
void test_load_invalid_position_type(void);
void test_load_empty_json(void);

int main(void) {
    printf("Running tests...\n");

    test_init_scene();

    test_load_valid_Scene();
    test_load_invalid_position_type();
    test_load_empty_json();

    printf("All tests passed!\n");
    return 0;
}
