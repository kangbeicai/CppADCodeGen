#ifndef CPPAD_CG_MSVC_COMPILER_INCLUDED
#define CPPAD_CG_MSVC_COMPILER_INCLUDED
/* --------------------------------------------------------------------------
 *  CppADCodeGen: C++ Algorithmic Differentiation with Source Code Generation
 *
 *  CppADCodeGen is distributed under multiple licenses:
 *
 *   - Eclipse Public License Version 1.0 (EPL1), and
 *   - GNU General Public License Version 3 (GPL3).
 * ----------------------------------------------------------------------------
 */

#if CPPAD_CG_SYSTEM_WIN

#include <regex>

namespace CppAD {
namespace cg {

inline std::string findVisualStudioVcvars64() {
    const char* programFilesX86 = std::getenv("ProgramFiles(x86)");
    std::string vswhere = std::string(programFilesX86 != nullptr ? programFilesX86
                                                                  : "C:\\Program Files (x86)") +
                          "\\Microsoft Visual Studio\\Installer\\vswhere.exe";
    if (system::isFile(vswhere)) {
        std::string command = system::quoteCommandArg(vswhere) +
            " -latest -property installationPath 2>nul";
        FILE* pipe = _popen(command.c_str(), "r");
        if (pipe != nullptr) {
            std::string install;
            char buffer[1024];
            while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
                install += buffer;
            }
            _pclose(pipe);
            while (!install.empty() &&
                   (install.back() == '\n' || install.back() == '\r' ||
                    install.back() == ' ' || install.back() == '\t')) {
                install.pop_back();
            }
            std::string vcvars = install + "\\VC\\Auxiliary\\Build\\vcvars64.bat";
            if (!install.empty() && system::isFile(vcvars)) {
                return vcvars;
            }
        }
    }

    const char* candidates[] = {
        "C:\\Program Files\\Microsoft Visual Studio\\2022\\Community\\VC\\Auxiliary\\Build\\vcvars64.bat",
        "C:\\Program Files\\Microsoft Visual Studio\\2022\\Professional\\VC\\Auxiliary\\Build\\vcvars64.bat",
        "C:\\Program Files\\Microsoft Visual Studio\\2022\\Enterprise\\VC\\Auxiliary\\Build\\vcvars64.bat",
        "C:\\Program Files (x86)\\Microsoft Visual Studio\\2019\\Community\\VC\\Auxiliary\\Build\\vcvars64.bat",
        "C:\\Program Files (x86)\\Microsoft Visual Studio\\2019\\Professional\\VC\\Auxiliary\\Build\\vcvars64.bat",
        "C:\\Program Files (x86)\\Microsoft Visual Studio\\2019\\Enterprise\\VC\\Auxiliary\\Build\\vcvars64.bat",
        nullptr
    };
    for (int i = 0; candidates[i] != nullptr; ++i) {
        if (system::isFile(candidates[i])) {
            return candidates[i];
        }
    }
    return "";
}

inline int runMsvcTool(const std::string& tool,
                       const std::vector<std::string>& args,
                       std::string* output = nullptr) {
    std::string command;
    if (std::system((tool + " /? >nul 2>nul").c_str()) == 0) {
        command = tool;
    } else {
        const std::string vcvars = findVisualStudioVcvars64();
        if (vcvars.empty()) {
            throw CGException("Cannot find Visual Studio vcvars64.bat for ", tool);
        }
        command = "cmd.exe /C \"call " + system::quoteCommandArg(vcvars) +
                  " >nul && " + tool;
    }

    for (const std::string& arg : args) {
        command += " ";
        command += system::quoteCommandArg(arg);
    }
    if (command.rfind("cmd.exe /C \"", 0) == 0) {
        command += "\"";
    }
    command += " 2>&1";

    FILE* pipe = _popen(command.c_str(), "r");
    if (pipe == nullptr) {
        throw CGException("Failed to execute ", tool);
    }
    std::string text;
    char buffer[4096];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        text += buffer;
    }
    const int rc = _pclose(pipe);
    if (output != nullptr) {
        *output = text;
    }
    if (rc != 0) {
        throw CGException("Command failed: ", command, "\n", text);
    }
    return rc;
}

/**
 * C compiler class used to create a dynamic library with Microsoft Visual C++.
 */
template<class Base>
class MsvcCompiler : public AbstractCCompiler<Base> {
public:
    MsvcCompiler() : AbstractCCompiler<Base>("cl.exe") {
        this->_compileFlags.push_back("/O2");
        this->_compileFlags.push_back("/fp:precise");
        this->_saveToDiskFirst = true;
    }

    MsvcCompiler(const MsvcCompiler& orig) = delete;
    MsvcCompiler& operator=(const MsvcCompiler& rhs) = delete;

    void compileSources(const std::map<std::string, std::string>& sources,
                        bool posIndepCode,
                        JobTimer* timer = nullptr) override {
        (void)posIndepCode;
        AbstractCCompiler<Base>::compileSources(
            sources, false, timer, ".obj", this->_ofiles);
    }

    void buildDynamic(const std::string& library,
                      JobTimer* timer = nullptr) override {
        if (timer != nullptr) {
            timer->startingJob("'" + library + "'", JobTimer::COMPILING_DYNAMIC_LIBRARY);
        } else if (this->_verbose) {
            std::cout << "building library '" << library << "'" << std::endl;
        }

        std::vector<std::string> exports = collectExports();
        std::vector<std::string> linkArgs;
        linkArgs.push_back("/NOLOGO");
        linkArgs.push_back("/DLL");
        linkArgs.push_back("/OUT:" + library);
        for (const std::string& flag : this->_compileLibFlags) {
            linkArgs.push_back(flag);
        }
        for (const std::string& flag : this->_linkFlags) {
            linkArgs.push_back(flag);
        }
        if (!exports.empty()) {
            system::createFolder(this->_tmpFolder);
            const std::string defPath = system::createPath(this->_tmpFolder, "cppadcg_exports.def");
            std::ofstream def(defPath.c_str(), std::ios::binary);
            def << "EXPORTS\n";
            for (const std::string& ex : exports) {
                def << "  " << ex << "\n";
            }
            def.close();
            linkArgs.push_back("/DEF:" + defPath);
        }
        for (const std::string& obj : this->_ofiles) {
            linkArgs.push_back(obj);
        }

        system::createFolder(this->_tmpFolder);
        const std::string rspPath = system::createPath(this->_tmpFolder, "cppadcg_link.rsp");
        std::ofstream rsp(rspPath.c_str(), std::ios::binary);
        for (const std::string& arg : linkArgs) {
            rsp << system::quoteCommandArg(arg) << "\n";
        }
        rsp.close();

        std::vector<std::string> args;
        args.push_back("@" + rspPath);
        runMsvcTool("link.exe", args);

        if (timer != nullptr) {
            timer->finishedJob();
        }
    }

    virtual ~MsvcCompiler() = default;

protected:
    void compileSource(const std::string& source,
                       const std::string& output,
                       bool posIndepCode) override {
        (void)posIndepCode;
        static unsigned long counter = 0;
        system::createFolder(this->_sourcesFolder);
        const std::string path = system::createPath(
            this->_sourcesFolder, "cppadcg_inline_" + std::to_string(counter++) + ".c");
        std::ofstream out(path.c_str(), std::ios::binary);
        out << source;
        out.close();
        compileFile(path, output, false);
    }

    void compileFile(const std::string& path,
                     const std::string& output,
                     bool posIndepCode) override {
        (void)posIndepCode;
        std::vector<std::string> args;
        args.push_back("/nologo");
        args.push_back("/TC");
        args.insert(args.end(), this->_compileFlags.begin(), this->_compileFlags.end());
        args.push_back("/c");
        args.push_back(path);
        args.push_back("/Fo" + output);
        runMsvcTool("cl.exe", args);
    }

private:
    std::vector<std::string> collectExports() const {
        std::set<std::string> exports;
        const std::regex decl(
            R"(^\s*(?:unsigned\s+long|void|int|double|float)\s+([A-Za-z_][A-Za-z0-9_]*)\s*\()",
            std::regex::ECMAScript);
        for (const std::string& sourceName : this->_sfiles) {
            const std::string path = system::createPath(this->_sourcesFolder, sourceName);
            std::ifstream in(path.c_str());
            if (!in) {
                continue;
            }
            std::string line;
            while (std::getline(in, line)) {
                if (line.find("static") != std::string::npos) {
                    continue;
                }
                std::smatch m;
                if (std::regex_search(line, m, decl) && m.size() > 1) {
                    exports.insert(m[1].str());
                }
            }
        }
        return std::vector<std::string>(exports.begin(), exports.end());
    }
};

} // END cg namespace
} // END CppAD namespace

#endif
#endif
