# mystd

My personal small "standart" library for C.

# Building

Compile `nob.c`:

```sh
cc -o nob nob.c
```

Run it with build command:

```sh
./nob build
```

Avaliable commands:

- `build` - build the library;
- `test` - run test by name;
- `help` - print help.

Available options for `build` command:

- `-shared` - build shared library (default is static);
- `-release` - build in release mode (default is debug).

Available options for `test` command:

- test name (required);
- all build options.

# Useful stuff

- nob.h: https://github.com/tsoding/nob.h (need to unstip prefixes to not colide with my dynamic_array.h)
- utf8.h: https://github.com/sheredom/utf8.h
