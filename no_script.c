#define BUILDER_IMP
#define BUILDER_NO_WARNING
#include "builder.h"

/*
  Using builder functions without introducing
  the runtime scripts mode, which disable
  the custom entry point and the internal
  allocator.
  Functions that rely on local_alloc and local_free,
  freeze_ptr and release_ptr will redirect to
  malloc and free (freeze_ptr and release_ptr will be disables)
  The autorebuild is disabled and it's possible to trigger it
  manually and, if needed, add custom flags to handle more complex
  programs that rely on external library and need more complex
  linkage command, for example "gcc math_test.c -o math_test -lgmp -lm"
  
*/

int main(int argc, char** argv){
    srand(time(NULL));
    builder_main_auto_rebuild(
        NULL                    /* With this macro, specify NULL if no flags are specified in general */
        /* "-Wall", */
        /* "-Wextra" */
    );
    
    /* It's also possible to call its wrapper, which doesn't force the main to specify argc and/or argv */
    /* which are piped into the new executable during launch */
    
    /* auto_rebuild_imp(char* src_name, char* output_name, int argc, char** argv, char** flags); */

    /*
      Example of random word generation. Use C to specify the consonant,
      V the vowel, and 0 or anything different from V and C to generate any character.
      The length is specified by the amount of parameter specified, in this case the length
      of the result string would be 5.
    */
    
    printf("Hello world, %s\n", gen_word(C, V, 0, C, V));
    return 0;
}
