# Building the firmware

1. Install the GNU ARM Embedded toolchain.
2. Configure the build using the flags in `config.mk`.
3. Run `make`.

Build artifacts will be placed in the `build` directory. ELF, HEX, and BIN files
will all be generated, with filenames of the form
`(debug|release)-(platform).elf`
