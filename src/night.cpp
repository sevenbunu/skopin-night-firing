#include "skopin/night.hpp"
#include "skopin/kiln.hpp"

namespace skopin {

NightReport runNightFire(const std::vector<Ware>& queue) {
    NightReport report;
    std::vector<std::string> seen;
    std::vector<Ware> waiting;

    for (const Ware& ware : queue) {
        bool duplicate = false;
        for (const std::string& mark : seen) {
            if (mark == ware.mark) {
                duplicate = true;
                break;
            }
        }
        if (duplicate) {
            report.refused.push_back({ware.mark, "duplicate"});
            continue;
        }
        seen.push_back(ware.mark);

        if (validateWare(ware)) {
            report.refused.push_back({ware.mark, "invalid"});
        } else if (ware.thickness_mm > kCrackThicknessMm) {
            report.refused.push_back({ware.mark, "thick"});
        } else {
            waiting.push_back(ware);
        }
    }

    Kiln kiln;
    while (!waiting.empty()) {
        std::vector<Ware> batch{waiting.front()};
        waiting.erase(waiting.begin());
        Program program = batch.front().program;

        if (batch.front().kind != WareKind::Sagger) {
            bool skipped = false;
            std::size_t i = 0;
            while (i < waiting.size()) {
                const Ware& ware = waiting[i];
                if (ware.program != program || ware.kind == WareKind::Sagger) {
                    break;
                }
                if ((!skipped || ware.kind == WareKind::Rush) &&
                    fitsInKiln(batch, ware)) {
                    batch.push_back(ware);
                    waiting.erase(waiting.begin() + i);
                } else {
                    skipped = true;
                    ++i;
                }
            }
        }

        if (program == Program::Bisque) {
            if (kiln.door() == Door::Open) {
                kiln.close();
            }
            if (kiln.cone() == Cone::Bisque) {
                kiln.cool();
            }
        }
        if (kiln.door() == Door::Closed) {
            kiln.open();
        }
        for (std::size_t i = batch.size(); i > 0; --i) {
            kiln.load(batch[i - 1]);
        }
        kiln.close();
        kiln.fire();

        if (program == Program::Glaze) {
            if (kiln.cone() == Cone::Bisque) {
                kiln.fire();
            }
            kiln.cool();
            kiln.cool();
        }
        kiln.open();
        for (const Ware& ware : batch) {
            kiln.unload(ware.mark);
            report.passed.push_back(ware.mark);
        }

        bool keepHot = program == Program::Bisque && !waiting.empty() &&
                       waiting.front().program == Program::Glaze;
        if (!keepHot) {
            kiln.close();
            if (kiln.cone() == Cone::Bisque) {
                kiln.cool();
            }
        }
    }
    report.stokes = kiln.stokes();
    return report;
}

}  // namespace skopin
