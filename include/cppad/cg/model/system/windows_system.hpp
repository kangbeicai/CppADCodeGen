#ifndef CPPAD_CG_WINDOWS_SYSTEM_INCLUDED
#define CPPAD_CG_WINDOWS_SYSTEM_INCLUDED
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

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <direct.h>
#include <io.h>
#include <cctype>

#ifdef CONST
#undef CONST
#endif

namespace CppAD {
namespace cg {
namespace system {

template<class T>
const std::string SystemInfo<T>::DYNAMIC_LIB_EXTENSION = ".dll";

template<class T>
const std::string SystemInfo<T>::STATIC_LIB_EXTENSION = ".lib";

inline std::string getWorkingDirectory() {
    char buffer[MAX_PATH];
    if (_getcwd(buffer, sizeof(buffer)) == nullptr) {
        throw CGException("Failed to get current working directory");
    }
    return buffer;
}

inline void createFolder(const std::string& folder) {
    if (folder.empty()) {
        return;
    }
    if (_mkdir(folder.c_str()) != 0 && errno != EEXIST) {
        throw CGException("Failed to create directory '", folder, "'");
    }
}

inline std::string createPath(std::initializer_list<std::string> folders,
                              const std::string& file) {
    std::string path;
    for (const std::string& folder : folders) {
        if (folder.empty()) {
            continue;
        }
        path += folder;
        const char back = path.empty() ? '\0' : path.back();
        if (back != '\\' && back != '/') {
            path += "\\";
        }
    }
    path += file;
    return path;
}

inline std::string createPath(const std::string& folder,
                              const std::string& file) {
    return createPath({folder}, file);
}

inline std::string escapePath(const std::string& path) {
    return std::string("\"") + path + "\"";
}

inline std::string filenameFromPath(const std::string& path) {
    const size_t pos = path.find_last_of("\\/");
    return pos == std::string::npos ? path : path.substr(pos + 1);
}

inline std::string directoryFromPath(const std::string& path) {
    const size_t pos = path.find_last_of("\\/");
    if (pos == std::string::npos) {
        return ".\\";
    }
    return path.substr(0, pos + 1);
}

inline bool isAbsolutePath(const std::string& path) {
    return path.size() >= 3 &&
           std::isalpha(static_cast<unsigned char>(path[0])) &&
           path[1] == ':' &&
           (path[2] == '\\' || path[2] == '/');
}

inline bool isDirectory(const std::string& path) {
    const DWORD attrs = GetFileAttributesA(path.c_str());
    return attrs != INVALID_FILE_ATTRIBUTES &&
           (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

inline bool isFile(const std::string& path) {
    const DWORD attrs = GetFileAttributesA(path.c_str());
    return attrs != INVALID_FILE_ATTRIBUTES &&
           (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

inline std::string quoteCommandArg(const std::string& arg) {
    std::string out = "\"";
    for (char c : arg) {
        if (c == '"') {
            out += "\\\"";
        } else {
            out += c;
        }
    }
    out += "\"";
    return out;
}

inline void callExecutable(const std::string& executable,
                           const std::vector<std::string>& args,
                           std::string* stdOutErrMessage,
                           const std::string* stdInMessage) {
    if (stdInMessage != nullptr) {
        throw CGException("Windows callExecutable stdin is not supported");
    }

    std::string command = quoteCommandArg(executable);
    for (const std::string& arg : args) {
        command += " ";
        command += quoteCommandArg(arg);
    }
    command += " 2>&1";

    FILE* pipe = _popen(command.c_str(), "r");
    if (pipe == nullptr) {
        throw CGException("Failed to execute '", executable, "'");
    }

    std::string output;
    char buffer[4096];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        output += buffer;
    }
    const int rc = _pclose(pipe);
    if (stdOutErrMessage != nullptr) {
        *stdOutErrMessage = output;
    }
    if (rc != 0) {
        throw CGException("Command failed: ", command, "\n", output);
    }
}

} // END system namespace
} // END cg namespace
} // END CppAD namespace

#endif
#endif
