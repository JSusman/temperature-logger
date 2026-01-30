/*
 * STM32F411RETx Linker Script
 * 
 * This script defines the memory layout and tells the linker where to place
 * code (.text), initialized data (.data), and uninitialized data (.bss)
 * 
 * Memory Map for STM32F411RE:
 * - Flash: 512KB starting at 0x08000000 (non-volatile, read-only at runtime)
 * - SRAM:  128KB starting at 0x20000000 (volatile, read-write)
 */

/* Entry point - the first function to execute after reset */
ENTRY(Reset_Handler)

/* Highest address of the user mode stack - grows downward from end of RAM */
_estack = 0x20020000;    /* End of 128KB RAM (0x20000000 + 0x20000) */

/* Minimum heap size for malloc() - we'll keep it small for embedded */
_Min_Heap_Size = 0x200;   /* 512 bytes */

/* Minimum stack size - for main() and interrupt handlers */
_Min_Stack_Size = 0x400;  /* 1KB */

/* Define memory regions available on STM32F411RE */
MEMORY
{
  /* Flash memory: where your program code lives (non-volatile) */
  FLASH (rx)      : ORIGIN = 0x08000000, LENGTH = 512K
  
  /* RAM: where variables and stack live (volatile, lost on power-off) */
  RAM (xrw)       : ORIGIN = 0x20000000, LENGTH = 128K
}

/* Define output sections - where different types of data go */
SECTIONS
{
  /* .isr_vector section: Interrupt Vector Table
   * MUST be at the start of Flash (0x08000000)
   * Contains initial stack pointer and addresses of all interrupt handlers
   */
  .isr_vector :
  {
    . = ALIGN(4);           /* Align to 4-byte boundary */
    KEEP(*(.isr_vector))    /* KEEP prevents linker from removing this */
    . = ALIGN(4);
  } >FLASH

  /* .text section: Program code (instructions)
   * This is your actual firmware - all functions go here
   */
  .text :
  {
    . = ALIGN(4);
    *(.text)           /* All .text sections from all object files */
    *(.text*)          /* All .text.* sections (function sections) */
    *(.glue_7)         /* ARM/Thumb interworking code */
    *(.glue_7t)
    *(.eh_frame)       /* Exception handling frames */

    KEEP (*(.init))    /* Constructor functions */
    KEEP (*(.fini))    /* Destructor functions */

    . = ALIGN(4);
    _etext = .;        /* End of code section */
  } >FLASH

  /* .rodata section: Read-only data (constants, strings)
   * const variables and string literals go here
   */
  .rodata :
  {
    . = ALIGN(4);
    *(.rodata)         /* All read-only data */
    *(.rodata*)
    . = ALIGN(4);
  } >FLASH

  /* .ARM section: Exception handling and unwinding */
  .ARM.extab   : { *(.ARM.extab* .gnu.linkonce.armextab.*) } >FLASH
  .ARM : {
    __exidx_start = .;
    *(.ARM.exidx*)
    __exidx_end = .;
  } >FLASH

  /* .preinit_array, .init_array, .fini_array: C++ constructors/destructors
   * Used for global object initialization in C++
   */
  .preinit_array     :
  {
    PROVIDE_HIDDEN (__preinit_array_start = .);
    KEEP (*(.preinit_array*))
    PROVIDE_HIDDEN (__preinit_array_end = .);
  } >FLASH
  
  .init_array :
  {
    PROVIDE_HIDDEN (__init_array_start = .);
    KEEP (*(SORT(.init_array.*)))
    KEEP (*(.init_array*))
    PROVIDE_HIDDEN (__init_array_end = .);
  } >FLASH
  
  .fini_array :
  {
    PROVIDE_HIDDEN (__fini_array_start = .);
    KEEP (*(SORT(.fini_array.*)))
    KEEP (*(.fini_array*))
    PROVIDE_HIDDEN (__fini_array_end = .);
  } >FLASH

  /* .data section: Initialized variables
   * Lives in RAM but initial values stored in Flash
   * Startup code copies this from Flash to RAM
   * 
   * Example: int x = 42;  // Goes in .data
   */
  _sidata = LOADADDR(.data);  /* Start of initialization data in Flash */

  .data : 
  {
    . = ALIGN(4);
    _sdata = .;        /* Start of .data in RAM */
    *(.data)           /* All initialized data */
    *(.data*)

    . = ALIGN(4);
    _edata = .;        /* End of .data in RAM */
  } >RAM AT> FLASH     /* Runtime location: RAM, Load location: FLASH */

  /* .bss section: Uninitialized variables
   * Lives in RAM, initialized to zero by startup code
   * Doesn't take up Flash space (just RAM)
   * 
   * Example: int y;  // Goes in .bss (initialized to 0)
   */
  .bss :
  {
    . = ALIGN(4);
    _sbss = .;         /* Start of .bss */
    __bss_start__ = _sbss;
    *(.bss)
    *(.bss*)
    *(COMMON)

    . = ALIGN(4);
    _ebss = .;         /* End of .bss */
    __bss_end__ = _ebss;
  } >RAM

  /* ._user_heap_stack: Heap and stack area
   * Stack grows downward from _estack
   * Heap grows upward from end of .bss
   */
  ._user_heap_stack :
  {
    . = ALIGN(8);
    PROVIDE ( end = . );       /* End of .bss, start of heap */
    PROVIDE ( _end = . );
    . = . + _Min_Heap_Size;    /* Reserve minimum heap space */
    . = . + _Min_Stack_Size;   /* Reserve minimum stack space */
    . = ALIGN(8);
  } >RAM

  /* Remove debugging information to save space */
  /DISCARD/ :
  {
    libc.a ( * )
    libm.a ( * )
    libgcc.a ( * )
  }

  /* Debug sections - kept for debugging, not loaded to device */
  .ARM.attributes 0 : { *(.ARM.attributes) }
}