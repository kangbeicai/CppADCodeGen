#ifndef CPPAD_CG_WINDOWS_DYNAMICLIB_INCLUDED
#define CPPAD_CG_WINDOWS_DYNAMICLIB_INCLUDED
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

namespace CppAD {
namespace cg {

/**
 * Useful class to call the compiled source code in a dynamic library.
 * For the Windows operating system only.
 */
template<class Base>
class WindowsDynamicLib : public DynamicLib<Base> {
protected:
    const std::string _dynLibName;
    HMODULE _dynLibHandle;
    std::set<WindowsDynamicLibModel<Base>*> _models;

public:
    explicit WindowsDynamicLib(std::string dynLibName) :
        _dynLibName(std::move(dynLibName)),
        _dynLibHandle(nullptr) {

        std::string path = _dynLibName;
        if (!system::isAbsolutePath(path) &&
            !(path.size() >= 2 && path[0] == '.' &&
              (path[1] == '\\' || path[1] == '/' || path[1] == '.'))) {
            path = ".\\" + path;
        }

        _dynLibHandle = LoadLibraryA(path.c_str());
        CPPADCG_ASSERT_KNOWN(_dynLibHandle != nullptr,
                             ("Failed to dynamically load library '" + _dynLibName +
                              "' (GetLastError=" + std::to_string(GetLastError()) + ")").c_str())

        this->validate();
    }

    inline WindowsDynamicLib(WindowsDynamicLib&& other) noexcept :
        DynamicLib<Base>(std::move(other)),
        _dynLibName(std::move(other._dynLibName)),
        _dynLibHandle(other._dynLibHandle),
        _models(std::move(other._models)) {
        other._dynLibHandle = nullptr;
    }

    WindowsDynamicLib(const WindowsDynamicLib&) = delete;
    WindowsDynamicLib& operator=(const WindowsDynamicLib&) = delete;

    virtual std::unique_ptr<WindowsDynamicLibModel<Base>> modelWindowsDyn(const std::string& modelName) {
        std::unique_ptr<WindowsDynamicLibModel<Base>> m;
        auto it = this->_modelNames.find(modelName);
        if (it == this->_modelNames.end()) {
            return m;
        }
        m.reset(new WindowsDynamicLibModel<Base>(this, modelName));
        _models.insert(m.get());
        return m;
    }

    std::unique_ptr<FunctorGenericModel<Base>> modelFunctor(const std::string& modelName) override final {
        return std::unique_ptr<FunctorGenericModel<Base>>(modelWindowsDyn(modelName).release());
    }

    void* loadFunction(const std::string& functionName,
                       bool required = true) override {
        FARPROC functor = GetProcAddress(_dynLibHandle, functionName.c_str());
        if (required && functor == nullptr) {
            throw CGException("Failed to load function '", functionName,
                              "' (GetLastError=", GetLastError(), ")");
        }
        return reinterpret_cast<void*>(functor);
    }

    virtual ~WindowsDynamicLib() {
        for (WindowsDynamicLibModel<Base>* model : _models) {
            model->modelLibraryClosed();
        }

        if (_dynLibHandle != nullptr) {
            if (this->_onClose != nullptr) {
                (*this->_onClose)();
            }
            FreeLibrary(_dynLibHandle);
            _dynLibHandle = nullptr;
        }
    }

protected:
    virtual void destroyed(WindowsDynamicLibModel<Base>* model) {
        _models.erase(model);
    }

    friend class WindowsDynamicLibModel<Base>;
};

} // END cg namespace
} // END CppAD namespace

#endif
#endif
