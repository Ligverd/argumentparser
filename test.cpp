#include <cassert>
#include <cstring>

#include "lig/argumentparser.h"
#include "ut/check.h"

int splitn(char *str, char **argv, int maxarg)
{
  int argc = 0;
  char *token, *p = str;
  while (true) {
    token = strtok(p, " ");
    p = nullptr;
    if (token!=nullptr && argc<maxarg) {
      argv[argc++] = token;
    }else{
      break;
    }
  }
  return argc;
}

int main(int _argc, char **_argv)
{
  ut::Check check;

  int   argc = 0;
  char *argv[100];
  char buf[1024];

  {
    lig::ArgumentParser args("this test ArgumentParser\nauthor Ligverd <ligverd@gmail.com>", "1.0");

    args.exceptionUnknownKey = false;
    args.programName = "AnotherNameProgram";
    args.examples    = "-e -x t1 -x t2 fileout\n-t UDP --req console";

    std::vector<std::string> ex_tables;
    std::string defaultKey;
    std::string outFileName;
    bool enable;
    int  callCount=0;

    args.addArgument({"--enable","-e"}).bind(enable).description("enable description key");
    args.addArgument({"--ex-table","-x"}, "tablename").bind(ex_tables).call([&callCount]{callCount++;}).description("exclude table, possible several keys");
    args.addArgument({"--type","-t"}, "type", "TCP", {"TCP","UDP","UNIX"}).description("type");
    args.addArgument({"--default"}, "string", "Good").bind(defaultKey);
    args.addPosiArgument("outFileName","out.txt").bind(outFileName).require();
    args.addPosiArgument("filelog").description("save all aoutput to log file");

    snprintf(buf, sizeof(buf), "./program --enable --ex-table table1 --ex-table table2 --type TCP output.txt simplevalue --unknown-key");
    argc = splitn(buf, argv, 100);
    args.parse(argc, (char**)argv);

    check.test("bool key", args.has("--enable"));
    check.test("single value", args.get<std::string>("--type") == "TCP");
    std::vector<std::string> tables = args.get<std::vector<std::string>>("--ex-table");
    check.test("get values", tables == std::vector<std::string>({"table1","table2"}) );
    check.test("bind values[]", ex_tables == std::vector<std::string>({"table1","table2"}) );
    check.test("bind bool", enable == true);
    check.test("default and bind value", defaultKey == "Good");
    check.test("positional arg", outFileName == "output.txt");
    check.test("positionals args", args.getPositionalArgs() == std::vector<std::string>({"output.txt","simplevalue"}) );
    check.test("call", callCount==2);

    args.addArgument({"--req"}, "reqval").require().description("require key with value");

    try {
      args.parse(argc, (char**)argv);
    }catch(const std::exception& e) {
      check.test("requere key, exception", std::string(e.what()) == "require  --req");
    }

    snprintf(buf, sizeof(buf), "./program --enable --ex-table table1 --ex-table table2 --type TCP --unknown-key fileoutput --req");
    argc = splitn(buf, argv, 100);

    try {
      args.parse(argc, (char**)argv);
    }catch(const std::exception& e) {
      check.test("requere value, exception", std::string(e.what()) == "key --req require value");
    }

    snprintf(buf, sizeof(buf), "./program --enable --ex-table table1 --ex-table table2 --type TCP --unknown-key fileoutput --req val");
    argc = splitn(buf, argv, 100);
    args.parse(argc, (char**)argv);

    check.test("require key value", args.get<std::string>("--req") == "val");

    args.printHelp();
  }

  assert(check.all_tests_passed);
  return check.all_tests_passed ? 0:1;
}


