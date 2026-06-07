#include <fcntl.h>    // open
#include <unistd.h>   // close
#include <sys/stat.h> // stat
#include <sys/mman.h> // mmap
#include <stdlib.h>   // mkstemp

#include <print>
#include <cerrno>
#include <chrono>
#include <vector>
#include <ranges>
#include <cstring>
#include <algorithm>
#include <string_view>
#include <filesystem>

int main(int argc, char **argv)
{
    if (argc < 2)
    {
        std::println(stderr, "Usage: {} <input_file>", argv[0]);
        return 1;
    }

    // Open and memory map file
    std::filesystem::path input_path(argv[1]);
    int fd = open(input_path.c_str(), O_RDWR);
    if (fd == -1)
    {
        std::println(stderr, "Error opening file: {}", input_path);
        return 1;
    }

    struct stat sb;
    if (fstat(fd, &sb) == -1)
    {
        std::println(stderr, "fstat: {}", std::strerror(errno));
        return 1;
    }

    char *mmap_addr = static_cast<char *>(mmap(nullptr, sb.st_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0));
    if (mmap_addr == MAP_FAILED)
    {
        std::println(stderr, "mmap: {}", std::strerror(errno));
        return 1;
    }

    // Convert lines to vector of string views
    auto values = std::string_view(mmap_addr) | std::views::split('\n') | std::views::transform([](auto r)
                                                                                                { return std::string_view(r.begin(), r.end()); }) |
                  std::ranges::to<std::vector>();
    if (values.empty())
    {
        return 0;
    }

    // Sort
    auto start_time = std::chrono::steady_clock::now();
    std::ranges::sort(values);
    auto end_time = std::chrono::steady_clock::now();
    std::println("Sorting took {} ms", std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count());

    // Write out to another file and replace original file with it
    auto out_file_path = input_path;
    out_file_path.replace_extension(".tmp");
    int out_fd = open(out_file_path.c_str(), O_RDWR | O_CREAT | O_TRUNC, 0644);
    if (out_fd == -1)
    {
        std::println(stderr, "Error creating output file: {} - {}", out_file_path, std::strerror(errno));
        return 1;
    }

    FILE *out_file = fdopen(out_fd, "w");
    if (!out_file)
    {
        std::println(stderr, "fdopen: {}", std::strerror(errno));
        return 1;
    }
    // Set larger buffer to reduce number of syscalls
    setvbuf(out_file, nullptr, _IOFBF, 1 << 20 /* 1 MB buffer */);

    std::print(out_file, "{}", values[0]);
    for (auto s : values | std::views::drop(1))
    {
        // bug in std::print when setvbuf is called, use fputc and fwrite instead
        fputc('\n', out_file);
        fwrite(s.data(), 1, s.size(), out_file);
    }

    munmap(mmap_addr, sb.st_size);
    close(fd);
    fclose(out_file);

    std::print("Renaming {} to {}", out_file_path, input_path);
    std::filesystem::rename(out_file_path, input_path);

    return 0;
}
