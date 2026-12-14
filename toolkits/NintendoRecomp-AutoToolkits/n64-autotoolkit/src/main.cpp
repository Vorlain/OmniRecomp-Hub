#include "n64_analyzer/code_analyzer.hpp"
#include "n64_analyzer/fault_logger.hpp"
#include "n64_analyzer/libultra_detector.hpp"
#include "n64_analyzer/overlay_scanner.hpp"
#include "n64_analyzer/rom_loader.hpp"
#include "vr4300_lifter/cpp_emitter.hpp"
#include <format>
#include <iostream>

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: n64_recomp_cli <rom_path> [out_project_dir]\n";
        return 1;
    }

    auto rom = n64::RomImage::load_from_file(argv[1]);
    if (!rom) {
        std::cerr << "Failed to load or recognize N64 ROM.\n";
        return 1;
    }

    const auto& hdr = rom->header();
    std::cout << std::format("Title: {} ({} v1.{}) | Entry: {:#010x}\n",
                             hdr.internal_name, hdr.game_code, hdr.mask_rom_version, hdr.entry_point);

    n64::FaultLogger logger;
    n64::CodeAnalyzer analyzer(*rom, logger);
    auto report = analyzer.analyze_boot_segment();

    n64::LibultraDetector os_detector(*rom, logger);
    const auto os_matches = os_detector.detect_symbols(report);

    const std::filesystem::path out_dir = (argc >= 3) ? argv[2] : (std::string(hdr.game_code) + "_Recomp");
    n64::lifter::CppEmitter emitter(*rom, report, os_matches, logger);
    const auto stats = emitter.emit_project(out_dir);

    std::cout << std::format("Functions Emitted:     {}\n", stats.functions_emitted);
    std::cout << std::format("Auto-Hooked libultra:  {}\n", stats.libultra_hooks_emitted);
    std::cout << std::format("Instructions Emitted:  {}\n", stats.instructions_translated);
    std::cout << std::format("Unhandled Op Comments: {}\n", stats.unhandled_instructions);

    const auto html_out = out_dir / "n64_analysis_report.html";
    if (logger.export_html_report(html_out, *rom, report)) {
        std::cout << std::format("Project & Report Dir:  {}\n", std::filesystem::absolute(out_dir).string());
    }
    return 0;
}
