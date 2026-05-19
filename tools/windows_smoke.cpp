#include <cppad/cg/cppadcg.hpp>

#include <cmath>
#include <cstdio>
#include <exception>
#include <memory>
#include <string>
#include <vector>

namespace CppAD {
namespace local {
std::string temp_file(void) {
    char path[L_tmpnam];
    if (std::tmpnam(path) == nullptr) {
        return "cppadcg_windows_smoke.tmp";
    }
    return path;
}
} // namespace local
} // namespace CppAD

int main() {
#if !defined(_WIN32)
    std::puts("windows_smoke is only active on Windows");
    return 0;
#else
    try {
        using CGD = CppAD::cg::CG<double>;
        using ADCG = CppAD::AD<CGD>;

        std::vector<ADCG> ax(2);
        ax[0] = 1.0;
        ax[1] = 2.0;
        CppAD::Independent(ax);

        std::vector<ADCG> ay(1);
        ay[0] = ax[0] * ax[0] + CppAD::sin(ax[1]);
        CppAD::ADFun<CGD> fun(ax, ay);

        CppAD::cg::system::createFolder("codegen_cache");
        const std::string modelName = "cppadcg_windows_smoke";
        const std::string libBase = "codegen_cache/" + modelName;

        CppAD::cg::ModelCSourceGen<double> cgen(fun, modelName);
        cgen.setCreateForwardZero(true);
        cgen.setCreateReverseOne(true);

        CppAD::cg::ModelLibraryCSourceGen<double> libcgen(cgen);
        CppAD::cg::DynamicModelLibraryProcessor<double> processor(libcgen, libBase);
        CppAD::cg::MsvcCompiler<double> compiler;
        compiler.setCompileFlags({"/O2", "/fp:precise"});
        compiler.setVerbose(true);

        std::unique_ptr<CppAD::cg::DynamicLib<double>> dyn =
            processor.createDynamicLibrary(compiler);
        std::unique_ptr<CppAD::cg::GenericModel<double>> model =
            dyn ? dyn->model(modelName) : nullptr;
        if (!model || !model->isForwardZeroAvailable() || !model->isReverseOneAvailable()) {
            std::fprintf(stderr, "CppADCodeGen Windows dynamic model was not created\n");
            return 2;
        }

        std::vector<double> x{3.0, 0.25};
        std::vector<double> y(1);
        model->ForwardZero(
            CppAD::cg::ArrayView<const double>(x.data(), x.size()),
            CppAD::cg::ArrayView<double>(y.data(), y.size()));
        const double expected = x[0] * x[0] + std::sin(x[1]);
        const double forwardErr = std::abs(y[0] - expected);
        std::printf("ForwardZero y=%.17g expected=%.17g err=%.3e\n",
                    y[0], expected, forwardErr);
        if (forwardErr >= 1e-12) {
            return 3;
        }

        std::vector<double> ty(1, 0.0);
        std::vector<double> px(2, 0.0);
        std::vector<double> py(1, 1.0);
        model->ReverseOne(
            CppAD::cg::ArrayView<const double>(x.data(), x.size()),
            CppAD::cg::ArrayView<const double>(ty.data(), ty.size()),
            CppAD::cg::ArrayView<double>(px.data(), px.size()),
            CppAD::cg::ArrayView<const double>(py.data(), py.size()));
        const double gx = 2.0 * x[0];
        const double gy = std::cos(x[1]);
        const double reverseErr = std::max(std::abs(px[0] - gx), std::abs(px[1] - gy));
        std::printf("ReverseOne px=[%.17g %.17g] expected=[%.17g %.17g] err=%.3e\n",
                    px[0], px[1], gx, gy, reverseErr);
        if (reverseErr >= 1e-12) {
            return 4;
        }

        return 0;
    } catch (const std::exception& ex) {
        std::fprintf(stderr, "windows_smoke exception: %s\n", ex.what());
        return 1;
    } catch (...) {
        std::fprintf(stderr, "windows_smoke unknown exception\n");
        return 1;
    }
#endif
}
