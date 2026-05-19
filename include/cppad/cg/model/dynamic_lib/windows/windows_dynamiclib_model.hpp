#ifndef CPPAD_CG_WINDOWS_DYNAMICLIB_MODEL_INCLUDED
#define CPPAD_CG_WINDOWS_DYNAMICLIB_MODEL_INCLUDED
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
 * Useful class to call the compiled model in a dynamic library.
 * For the Windows operating system only.
 */
template<class Base>
class WindowsDynamicLibModel : public FunctorGenericModel<Base> {
protected:
    WindowsDynamicLib<Base>* _dynLib;

public:
    WindowsDynamicLibModel(WindowsDynamicLibModel&& other) noexcept :
        FunctorGenericModel<Base>(std::move(other)),
        _dynLib(other._dynLib) {
        other._dynLib = nullptr;
    }

    virtual ~WindowsDynamicLibModel() {
        if (_dynLib != nullptr) {
            _dynLib->destroyed(this);
        }
    }

protected:
    WindowsDynamicLibModel(WindowsDynamicLib<Base>* dynLib,
                           const std::string& name) :
        FunctorGenericModel<Base>(name),
        _dynLib(dynLib) {
        CPPADCG_ASSERT_UNKNOWN(_dynLib != nullptr);
        this->init();
    }

    WindowsDynamicLibModel(const WindowsDynamicLibModel&) = delete;
    WindowsDynamicLibModel& operator=(const WindowsDynamicLibModel&) = delete;

    void* loadFunction(const std::string& functionName,
                       bool required = true) override {
        return _dynLib->loadFunction(functionName, required);
    }

    void modelLibraryClosed() override {
        _dynLib = nullptr;
        FunctorGenericModel<Base>::modelLibraryClosed();
    }

    friend class WindowsDynamicLib<Base>;
};

} // END cg namespace
} // END CppAD namespace

#endif
#endif
