//
//      How a file is started from the command line : see shared/systems/common/runtime/arguments.c.
//
#define START_RULES "-c64 .d64 .d71 .d81 .g64 : -8 %s -type load\"*\",8,1\\nrun\\n" , \
                    ".d64 .d71 .d81 .g64 : -8 %s -type run\"*\"\\n" , \
                    ".crt .bin .rom : -cart %s" , \
                    "* : -load %p"
