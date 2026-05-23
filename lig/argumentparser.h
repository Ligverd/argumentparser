#ifndef LIG_ARGUMENTPARSER_H
#define LIG_ARGUMENTPARSER_H

#include <functional>
#include <iostream>
#include <list>
#include <vector>
#include <string>
#include <map>
#include <algorithm>

namespace lig {

class ArgumentParser {
private:
  class Argument{
    friend ArgumentParser;
  protected:
    std::vector<std::string> value;
    std::vector<std::string> possibleValues;
    std::string              defaultValue;

    bool        hasValue  = false;
    bool        isRequire = false;
    bool        exists    = false;

    std::string             shortValueName;
    std::string             descriptionText;
    std::function<void()>   bindFunction;
    std::function<void()>   callFunction;

  public:
    bool isValide(const std::string &val) {
      if (val.empty() && !possibleValues.empty())
        return false;

      if (!val.empty() && !possibleValues.empty() && std::find(possibleValues.begin(), possibleValues.end(), val) == possibleValues.end())
        return false;

      return true;
    }

    Argument& call(std::function<void()> f) {
      callFunction = f;
      return *this;
    }

    /*
    template<typename... Args>
    Argument& bind(const std::string format, Args&... args) {
      bindFunction = [this, format, &args...](){
        sscanf(value[0].c_str(), format.c_str(), &args...);
      };
      return *this;
    }
    */

    template<typename T>
    Argument& bind(T &v) {
      bindFunction = [&](){
        v = value[0];
      };
      return *this;
    }

    Argument& bind(std::string &v) {
      bindFunction = [&](){
        v = value.empty()?"":value[0];
      };
      return *this;
    }

    Argument& bind(bool &v) {
      bindFunction = [&](){
        v = value.empty()?exists:(std::stoi(value[0]) != 0);
      };
      return *this;
    }

    Argument& bind(int &v) {
      bindFunction = [&](){
        v = std::stoi(value[0]);
      };
      return *this;
    }

    Argument& bind(float &v) {
      bindFunction = [&](){
        v = std::stof(value[0]);
      };
      return *this;
    }

    Argument& bind(double &v) {
      bindFunction = [&](){
        v = std::stod(value[0]);
      };
      return *this;
    }

    Argument& bind(std::vector<std::string> &v) {
      bindFunction = [&](){
        v = value;
        for (auto it = v.begin(); it != v.end();) {
          if (it->empty())
            it = v.erase(it);
          else
            it++;
        }
      };
      return *this;
    }

    Argument& require() {
      isRequire = true;
      return *this;
    }

    Argument& description(const std::string text) {
      descriptionText = text;
      return *this;
    }

  };

  void requireArgumentCheck(std::list<Argument>& listArgumens, bool isKeys=true);


  std::list<Argument>              arguments;
  std::map<std::string, Argument*> keys;
  std::list<Argument>              positionals;

  std::string programCmd;
public:
  std::string programName;
  std::string programVersion;
  std::string programDepends;
  std::string programDescription;
  std::string examples;
  bool        exceptionUnknownKey = true;

  ArgumentParser(const std::string& description = "", const std::string& version = "");

  Argument& addArgument(const std::vector<std::string>& names);
  Argument& addArgument(const std::vector<std::string>& names, const std::string& shortValueName, const std::string& defaultValue = "", const std::vector<std::string>& possibleValues = {});
  Argument& addPosiArgument(const std::string& shortValueName = "", const std::string& defaultValue = "", const std::vector<std::string>& possibleValues = {});

  void parse(int argc, char* argv[], bool requireCheck = true);
  void reset();

  template<typename T>
  T get(const std::string& name) const
  {
    T v;

    auto it = keys.find(name);
    if (it != keys.end()) {
      Argument *a = it->second;
      a->bind(v).bindFunction();
    }

    return v;
  }

  bool has(const std::string& name) const;
  bool has(const std::vector<std::string>& names) const;
  int  argumentsProcessed();
  int  argumentsCount();

  std::vector<std::string> getPositionalArgs() const;

  void printHelp(bool shortMode = false) const;
};


}

#endif
