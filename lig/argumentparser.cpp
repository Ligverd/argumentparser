#include "argumentparser.h"

using namespace lig;

ArgumentParser::ArgumentParser(const std::string &description, const std::string &version)
  : programDescription(description),
    programVersion(version)
{
  addArgument({"--help"}).call([&](){
    printHelp();
    exit(0);
  }).description("print this help");

  addArgument({"--version"}).call([&](){
    std::cout << "version " << programVersion << std::endl;
    exit(0);
  }).description("show version");
}

ArgumentParser::Argument &ArgumentParser::addArgument(const std::vector<std::string> &names)
{
  Argument *arg = nullptr;

  // if arg name exists remove
  for (auto &name: names) {
    auto it = keys.find(name);
    if (it != keys.end()) {
      arg = it->second;
      keys.erase(it);
      // remove other keys with arg
      for (auto it = keys.begin(); it != keys.end();) {
        if (arg == &*it->second)
          it = keys.erase(it);
        else
          it++;
      }
      // remove arg
      for (auto it = arguments.begin(); it != arguments.end(); it++) {
        if (arg == &*it) {
          arguments.erase(it);
          break;
        }
      }
    }
  }

  arguments.emplace_back();
  arg = &arguments.back();

  for (auto &name: names) {
    keys[name] = arg;
  }

  return *arg;
}

ArgumentParser::Argument &ArgumentParser::addArgument(const std::vector<std::string> &names, const std::string &shortValueName, const std::string &defaultValue, const std::vector<std::string> &possibleValues)
{
  Argument &arg = addArgument(names);

  arg.hasValue       = true;
  arg.shortValueName = shortValueName;
  arg.possibleValues = possibleValues;
  arg.defaultValue   = defaultValue;

  if (!arg.isValide(defaultValue))
    throw std::runtime_error("defaultValue '" + defaultValue + "' not in possibleValues");

  return arg;
}

ArgumentParser::Argument &ArgumentParser::addPosiArgument(const std::string &shortValueName, const std::string &defaultValue, const std::vector<std::string> &possibleValues)
{
  positionals.emplace_back();
  Argument &arg = positionals.back();

  arg.hasValue       = true;
  arg.shortValueName = shortValueName;
  arg.possibleValues = possibleValues;
  arg.defaultValue   = defaultValue;

  if (!arg.isValide(defaultValue))
    throw std::runtime_error("defaultValue '" + defaultValue + "' not in possibleValues");

  return arg;
}



void ArgumentParser::parse(int argc, char *argv[], bool requireCheck)
{
  reset();

  programCmd = argv[0];
  size_t lastSlash = programCmd.find_last_of("/\\");
  programCmd = (lastSlash == std::string::npos)?programCmd:programCmd.substr(lastSlash+1);

  auto itPosi = positionals.begin();

  for (int i = 1; i < argc; ++i) {
    std::string str = argv[i];

    bool isKey = (str.substr(0,1) == "-");

    auto it = keys.find(str);
    Argument *arg = nullptr;

    if (it != keys.end()) {
      arg = it->second;
      arg->exists = true;
      if (arg->hasValue) {
        if (++i >= argc)
          throw std::runtime_error("key "+ str +" require value");
        if (!arg->isValide(argv[i]))
          throw std::runtime_error("value '" + std::string(argv[i]) + "' not in possibleValues");

        arg->value.push_back(argv[i]);
      }
    }else if (!isKey){
      if (itPosi == positionals.end()) {
        positionals.emplace_back();
        itPosi = std::prev(positionals.end());
      }
      arg = &*itPosi;
      arg->exists = true;
      arg->value.push_back(argv[i]);
      itPosi++;
    }else if (exceptionUnknownKey){
      throw std::runtime_error("unknown key '" + str +"'");
    }

    if (arg!=nullptr) {
      if (arg->bindFunction)
        arg->bindFunction();
      if (arg->callFunction)
        arg->callFunction();
    }
  }

  if (requireCheck) {
    requireArgumentCheck(arguments);
    requireArgumentCheck(positionals, false);
  }
}

void ArgumentParser::reset()
{
  for (auto &arg : arguments) {
    arg.exists = false;
    arg.value.clear();
  }

  for (auto it = positionals.begin(); it != positionals.end(); ) {
    Argument &arg = *it;
    if (arg.hasValue) {
      arg.exists = false;
      arg.value.clear();
      it++;
    }else{
      it = positionals.erase(it);
    }
  }
}

void ArgumentParser::requireArgumentCheck(std::list<Argument> &listArgumens, bool isKeys)
{
  for (Argument &arg : listArgumens) {
    if (arg.exists)
      continue;

    if (arg.isRequire) {
      std::string result;
      if (isKeys) {
        for (const auto& pair : keys) {
          if (pair.second == &arg) {
            result += " " + pair.first;
          }
        }
      }else{
        result += " " + arg.shortValueName;
      }
      throw std::runtime_error("require " + result);
    }

    // set defaultValue if key not exist and not require
    arg.value.push_back(arg.defaultValue);
    if (arg.bindFunction)
      arg.bindFunction();
  }
}


bool ArgumentParser::has(const std::string &name) const
{
  auto it = keys.find(name);
  if (it != keys.end()) {
    return it->second->exists;
  }
  return false;
}

bool ArgumentParser::has(const std::vector<std::string> &names) const
{
  for (const auto &name : names) {
    if (!has(name))
      return false;
  }

  return true;
}

int ArgumentParser::argumentsProcessed()
{
  int c = 0;

  for (auto &arg : arguments) {
    if (arg.exists)
      c++;
  }

  return c;
}

int ArgumentParser::argumentsCount()
{
  return arguments.size();
}

std::vector<std::string> ArgumentParser::getPositionalArgs() const
{
  std::vector<std::string> data;
  for (const Argument &arg : positionals) {
    data.push_back(arg.value[0]);
  }
  return data;
}

void ArgumentParser::printHelp(bool shortMode) const
{
  struct LongHelp {
    std::string k1;
    std::string k2;
    std::string vN;
    std::string desc;
    std::string poss;
  };

  int maxLenK1 = 0;
  int maxLenK2 = 0;
  std::list<LongHelp> longHelp;

  if (!shortMode) {
    std::cout << (programName.empty()?programCmd:programName) << " " << programVersion;
    if (!programDepends.empty())
      std::cout << " build with " << programDepends;
    std::cout << std::endl;

    if (!programDescription.empty())
      std::cout << programDescription << std::endl;
  }

  std::cout << "Usage: " << programCmd;

  std::string str_delim = "";

  for (auto &arg : arguments) {
    std::vector<std::string> agg_key;

    for (const auto& pair : keys) {
      if (pair.second == &arg) {
        agg_key.push_back(pair.first);

        int lenKey = pair.first.size();
        if (agg_key.size() == 1 && lenKey > maxLenK1)
          maxLenK1 = lenKey;
        if (agg_key.size() == 2 && lenKey > maxLenK2)
          maxLenK2 = lenKey;
      }
    }

    std::cout << " ";

    if (!arg.isRequire)
      std::cout << "[";

    str_delim = "";
    for (auto &key : agg_key) {
      std::cout << str_delim << key;
      str_delim = "|";
    }

    if (arg.hasValue)
      std::cout << " " << (arg.shortValueName.empty()?"<value>":"<"+arg.shortValueName)+">";

    if (!arg.isRequire)
      std::cout << "]";

    if (!shortMode) {
      LongHelp h;
      int count = agg_key.size();
      h.k1 = (count>0)?agg_key[0]:"";
      h.k2 = (count>1)?agg_key[1]:"";
      h.vN = arg.shortValueName.empty()?"":"<"+arg.shortValueName+"> ";
      h.desc = (arg.defaultValue.empty()?"":"default '"+arg.defaultValue+"' ") + arg.descriptionText;
      if (!arg.possibleValues.empty()) {
        str_delim = "";
        for (auto &v : arg.possibleValues) {
          h.poss += str_delim + v;
          str_delim = "|";
        }
      }
      longHelp.push_back(h);
    }
  }

  for (auto &arg : positionals) {
    if (!arg.hasValue)
      continue;

    std::cout << " ";

    if (!arg.isRequire)
      std::cout << "[";

    std::cout << (arg.shortValueName.empty()?"value":arg.shortValueName);

    if (!arg.isRequire)
      std::cout << "]";


    LongHelp h;
    h.k1 = arg.shortValueName.empty()?"arg":arg.shortValueName;
    h.desc = (arg.defaultValue.empty()?"":"default '"+arg.defaultValue+"' ") + arg.descriptionText;
    if (!arg.possibleValues.empty()) {
      str_delim = "";
      for (auto &v : arg.possibleValues) {
        h.poss += str_delim + v;
        str_delim = "|";
      }
    }
    longHelp.push_back(h);
  }

  std::cout << std::endl;

  if (shortMode)
    return;

  std::string format = "\n  %-"+std::to_string(maxLenK1)+"s %-"+std::to_string(maxLenK2)+"s %s%s";

  for (auto &h : longHelp) {
    printf(format.c_str(), h.k1.c_str(), h.k2.c_str(), h.vN.c_str(), h.desc.c_str());
  }
  std::cout << std::endl;


  for (auto &h : longHelp) {
    if (h.poss.empty())
      continue;
    printf("\n%s - %s", h.vN.c_str(), h.poss.c_str());
  }
  std::cout << std::endl;

  if (!examples.empty())
    std::cout << "\nExamples:" << std::endl << examples << std::endl;
}


