#include "umm/umm.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <string>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

#ifndef M0_FIXTURE_DIR
#error "M0_FIXTURE_DIR must be defined"
#endif

#ifndef M0_EXIFTOOL_SCRIPT
#error "M0_EXIFTOOL_SCRIPT must be defined"
#endif

#ifndef M0_PERL_EXECUTABLE
#error "M0_PERL_EXECUTABLE must be defined"
#endif

namespace {

namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;

const fs::path kFixtureRoot{M0_FIXTURE_DIR};

std::vector<fs::path> fixture_paths() {
    std::vector<fs::path> paths;
    for (const auto& entry : fs::recursive_directory_iterator(kFixtureRoot)) {
        if (entry.is_regular_file() && entry.path().filename() != "manifest.json") {
            paths.push_back(entry.path());
        }
    }
    std::sort(paths.begin(), paths.end());
    return paths;
}

void configure_exiftool(bool enabled, int max_processes = 1) {
    umm::ExifToolConfig config;
    config.max_processes = max_processes;
    if (enabled) {
        config.exiftool_script = fs::path{M0_EXIFTOOL_SCRIPT};
        config.perl_interpreter = fs::path{M0_PERL_EXECUTABLE};
    } else {
        config.exiftool_script =
            fs::temp_directory_path() / "pimio-m0-no-exiftool";
    }
    umm::BackendManager::instance().configureExifTool(std::move(config));
}

bool available(const std::string& id) {
    const auto* backend = umm::BackendManager::instance().get(id);
    return backend && backend->availability().available;
}

std::string status(const umm::Result<umm::Metadata>& result) {
    if (result.ok()) {
        return "ok";
    }
    return "error=" + std::to_string(static_cast<int>(result.error().code)) +
           " " + result.error().message;
}

int inspect_corpus(const std::vector<fs::path>& paths) {
    std::size_t successes = 0;
    for (const auto& path : paths) {
        const auto result = umm::read(path);
        successes += result.ok() ? 1U : 0U;
        std::cout << "fixture " << fs::relative(path, kFixtureRoot).generic_string()
                  << ": " << status(result) << '\n';
    }
    std::cout << "corpus: " << successes << '/' << paths.size()
              << " files readable\n";
    return paths.empty() ? 1 : 0;
}

int inspect_technical() {
    const fs::path jpeg = kFixtureRoot / "images/jpeg-exif-offset.jpg";
    const fs::path heic = kFixtureRoot / "images/heic-still.heic";
    const fs::path video = kFixtureRoot / "video/audio-video.mp4";
    umm::ReadOptions options;
    options.backend = available("exiftool") ? "exiftool" : "exiv2";

    for (const auto& path : {jpeg, heic, video}) {
        const auto result = umm::read(path, options);
        std::cout << "technical " << path.filename().string() << ": "
                  << status(result);
        if (result.ok()) {
            const auto& tech = result.value().technical();
            std::cout << " cameraMake=" << tech.cameraMake.has_value()
                      << " cameraModel=" << tech.cameraModel.has_value()
                      << " lensModel=" << tech.lensModel.has_value()
                      << " orientation=" << tech.orientation.has_value()
                      << " pixelSize=" << tech.pixelSize.has_value();
        }
        std::cout << '\n';
    }

    options.upcast = std::vector<std::string>{"videoTechnical"};
    const auto video_upcast = umm::read(video, options);
    std::cout << "videoTechnical upcast: " << status(video_upcast);
    if (video_upcast.ok()) {
        std::cout << " properties=" << video_upcast.value().propertyIds().size();
        for (const auto& id : video_upcast.value().propertyIds()) {
            const auto value = video_upcast.value().get(id);
            if (value) {
                std::cout << ' ' << id << '=' << value->value.toString();
            }
        }
    }
    std::cout << '\n';
    return 0;
}

int benchmark_read_many(const std::vector<fs::path>& paths,
                        const std::string& backend) {
    constexpr int repetitions = 5;
    umm::ReadOptions full_options;
    full_options.backend = backend;
    auto start = Clock::now();
    for (int repeat = 0; repeat < repetitions; ++repeat) {
        for (const auto& path : paths) {
            (void)umm::read(path, full_options);
        }
    }
    const auto full_time =
        std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - start)
            .count();

    umm::ReadOptions selective_options;
    selective_options.backend = backend;
    selective_options.properties = std::vector<std::string>{
        "iptc.photo.dateCreated", "iptc.photo.title", "iptc.photo.description",
        "iptc.photo.keywords", "iptc.photo.imageRating",
        "technical.cameraMake", "technical.cameraModel", "technical.lensModel",
        "technical.orientation", "technical.pixelSize"};
    start = Clock::now();
    for (int repeat = 0; repeat < repetitions; ++repeat) {
        std::size_t callbacks = 0;
        const auto result = umm::readMany(
            paths, selective_options,
            [&callbacks](const fs::path&, umm::Result<umm::Metadata>) {
                ++callbacks;
            });
        if (!result.ok()) {
            std::cerr << "selective readMany failed: "
                      << result.error().message << '\n';
            return 1;
        }
        if (callbacks != paths.size()) {
            std::cerr << "readMany callback count mismatch: " << callbacks
                      << " != " << paths.size() << '\n';
            return 1;
        }
    }
    const auto batch_time =
        std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - start)
            .count();
    const auto files = paths.size() * repetitions;
    std::cout << "read benchmark backend=" << backend << " files=" << files
              << " full_us_per_file="
              << static_cast<double>(full_time) / static_cast<double>(files)
              << " selective_readMany_us_per_file="
              << static_cast<double>(batch_time) / static_cast<double>(files)
              << " full_total_us=" << full_time
              << " batch_total_us=" << batch_time << '\n';
    return 0;
}

int benchmark_concurrency(const fs::path& jpeg) {
    for (const std::string backend : {"exiv2", "exiftool"}) {
        if (!available(backend)) {
            continue;
        }
        for (const int parallelism : {1, 2, 4}) {
            configure_exiftool(available("exiftool"), parallelism);
            std::atomic<int> failures{0};
            const auto start = Clock::now();
            std::vector<std::thread> threads;
            for (int thread = 0; thread < 4; ++thread) {
                threads.emplace_back([&] {
                    umm::ReadOptions options;
                    options.backend = backend;
                    for (int iteration = 0; iteration < 4; ++iteration) {
                        if (!umm::read(jpeg, options).ok()) {
                            ++failures;
                        }
                    }
                });
            }
            for (auto& thread : threads) {
                thread.join();
            }
            const auto elapsed =
                std::chrono::duration_cast<std::chrono::milliseconds>(
                    Clock::now() - start)
                    .count();
            std::cout << "concurrency backend=" << backend
                      << " exiftool_processes=" << parallelism
                      << " reads=16 elapsed_ms=" << elapsed
                      << " failures=" << failures.load() << '\n';
            if (failures != 0) {
                return 1;
            }
        }
    }
    return 0;
}

int check_cancellation(const std::vector<fs::path>& paths,
                       const std::string& backend) {
    if (paths.size() < 3) {
        return 1;
    }
    umm::CancelToken token = umm::CancelToken::create();
    umm::ReadOptions options;
    options.backend = backend;
    options.cancel = token;
    int callbacks = 0;
    const auto start = Clock::now();
    const auto result = umm::readMany(
        paths, options,
        [&](const fs::path&, umm::Result<umm::Metadata>) {
            ++callbacks;
            token.cancel();
        });
    const auto elapsed =
        std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start)
            .count();
    std::cout << "cancel backend=" << backend << " callbacks=" << callbacks
              << " elapsed_ms=" << elapsed << " status="
              << (result.ok() ? "unexpected-success"
                              : std::to_string(static_cast<int>(result.error().code)))
              << '\n';
    return result.ok() || result.error().code != umm::ErrorCode::cancelled ||
                   callbacks != 1
               ? 1
               : 0;
}

int benchmark_durable_write(const fs::path& jpeg) {
    constexpr int repetitions = 5;
    const fs::path target_dir =
        fs::temp_directory_path() / "pimio-libumm-m0-durable";
    fs::create_directories(target_dir);
    const auto start = Clock::now();
    for (int i = 0; i < repetitions; ++i) {
        const fs::path copy = target_dir / ("durable-" + std::to_string(i) + ".jpg");
        fs::copy_file(jpeg, copy, fs::copy_options::overwrite_existing);
        umm::ReadOptions read_options;
        read_options.backend = "exiv2";
        const auto metadata = umm::read(copy, read_options);
        if (!metadata.ok()) {
            fs::remove_all(target_dir);
            return 1;
        }
        umm::Metadata edited = metadata.value();
        if (!edited.setTitle(
                 umm::LangAlt{{"x-default", "pimio M0 durable spike"}})
                 .ok()) {
            fs::remove_all(target_dir);
            return 1;
        }
        umm::WriteOptions options;
        options.backend = "exiv2";
        options.policy = umm::StoragePolicy::embedded_only;
        options.durable = true;
        const auto written = umm::write(copy, edited, options);
        if (!written.ok()) {
            std::cerr << "durable write failed: " << written.error().message << '\n';
            fs::remove_all(target_dir);
            return 1;
        }
        const auto reread = umm::read(copy, read_options);
        if (!reread.ok() || !reread.value().title()) {
            fs::remove_all(target_dir);
            return 1;
        }
        const auto title = reread.value().title();
        const auto* languages =
            std::get_if<umm::LangAlt>(&title->value.data);
        if (!languages ||
            languages->find("x-default") == languages->end() ||
            languages->at("x-default") != "pimio M0 durable spike") {
            fs::remove_all(target_dir);
            return 1;
        }
    }
    const auto elapsed =
        std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - start)
            .count();
    fs::remove_all(target_dir);
    std::cout << "durable_write backend=exiv2 writes=" << repetitions
              << " average_us="
              << static_cast<double>(elapsed) / static_cast<double>(repetitions)
              << '\n';
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "usage: pimio_libumm_m0_spike with-exiftool|without-exiftool\n";
        return 2;
    }
    const std::string mode = argv[1];
    const bool with_exiftool = mode == "with-exiftool";
    if (!with_exiftool && mode != "without-exiftool") {
        std::cerr << "unknown mode: " << mode << '\n';
        return 2;
    }
    configure_exiftool(with_exiftool);
    if (!available("exiv2") ||
        (with_exiftool && !available("exiftool")) ||
        (!with_exiftool && available("exiftool"))) {
        std::cerr << "backend availability does not match mode\n";
        return 1;
    }
    std::cout << "mode=" << mode
              << " exiv2=" << available("exiv2")
              << " exiftool=" << available("exiftool") << '\n';

    const auto paths = fixture_paths();
    if (inspect_corpus(paths) != 0 || inspect_technical() != 0) {
        return 1;
    }
    const std::string benchmark_backend =
        with_exiftool ? "exiftool" : "exiv2";
    if (benchmark_read_many(paths, benchmark_backend) != 0 ||
        benchmark_concurrency(kFixtureRoot / "images/jpeg-exif-offset.jpg") != 0 ||
        check_cancellation(paths, benchmark_backend) != 0 ||
        benchmark_durable_write(kFixtureRoot / "images/jpeg-exif-offset.jpg") != 0) {
        return 1;
    }
    std::cout << "binary_bytes=" << fs::file_size(argv[0]) << '\n';
    return 0;
}
