![C++11](https://img.shields.io/badge/C%2B%2B-11-blue)
![License](https://img.shields.io/badge/license-MIT-green)

# ArgumentParser

A simple command-line argument parser for C++11. Two files, 540 lines, no dependencies other than STL.

## Features

- Positional and named arguments, mixed in any order
- Short and long flags (-ll, --loglevel)
- Repeatable keys (collected into an std::vector)
- Default values
- Allowed values list with automatic validation
- Required keys (.require()) — with clear error messages
- Callbacks on key triggers (useful for --help, --version, --list)
- Type-safe binding to variables via .bind(ref)
- Direct value access via .get<T>(key) and .get<std::vector<T>>(key)
- Key presence check via .has(key)
- Automatic --help generation from argument descriptions
- exceptionUnknownKey flag — throw or ignore on unknown keys
- Usage examples from the examples field, shown in --help

## Example

```cpp
#include "argumentparser.h"

int main(int argc, char *argv[])
{
  ArgumentParser args("Does something useful", "1.0");

  std::string input;
  int count = 1;
  bool verbose;

  args.addPosiArgument("input").bind(input).description("Input file").require();
  args.addArgument({"--count","-c"}, "N", "1").bind(count).description("Repeat count");
  args.addArgument({"--verbose","-v"}).bind(verbose).description("Verbose output");

  try {
    args.parse(argc, argv);
  } catch (const std::exception &e) {
    std::cerr << e.what() << std::endl;
    return 1;
  }

  // input and count are already filled via .bind()
  for (int i = 0; i < count; i++) {
    std::cout << input << std::endl;
  }
}
```

--help output:

```text
test 1.0 Does something useful
Usage: program [--count|-c <N>] [--verbose|-v] input

--help       print this help
--version    show version
--count   -c <N> default '1' Repeat count
--verbose -v Verbose output
input        Input file
```

## Repeatable keys

```cpp
std::vector<std::string> exclude;
args.addArgument({"--exclude","-x"}, "table").bind(exclude);
args.parse(argc, argv); // --exclude t1 --exclude t2 // exclude == {"t1", "t2"}
```

## Callback on key

```cpp
args.addArgument({"--list"}).call([](){
  std::cout << "Available modules: ..." << std::endl; exit(0);
}).description("Show module list");
```

## Allowed values

```cpp
args.addArgument({"--type","-t"}, "type", "TCP", {"TCP","UDP","UNIX"}); // --type WRONG → exception with a hint of allowed values
```

## Required keys

```cpp
args.addArgument({"--config","-cfg"}, "path").require();
// without --config → exception: "require --config"
// --config without a value → exception: "key --config require value"
```

## Building the test/demo

```text
mkdir .build && cd .build
cmake .. && make
test_argumentparser
```

## Using in your project

Simply copy the lig/ directory into your project.

## License

MIT © 2025 Ligverd ligverd@gmail.com
