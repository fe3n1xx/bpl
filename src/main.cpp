#include <iostream>
#include <fstream>
#include <filesystem>
#include <curl/curl.h>
#include <cstdlib>

namespace fs = std::filesystem;

// Callback function to write downloaded data into a file stream
size_t WriteCallback(void* ptr, size_t size, size_t nmemb, void* userdata) {
    std::ofstream* out = static_cast<std::ofstream*>(userdata);
    size_t totalBytes = size * nmemb;
    out->write(static_cast<char*>(ptr), totalBytes);
    return totalBytes;
}

bool downloadFile(const std::string& url, const fs::path& destinationFolder, const std::string& filename) {
    // Create the destination folder if it doesn't exist
    if (!fs::exists(destinationFolder)) {
        fs::create_directories(destinationFolder);
    }

    fs::path fullPath = destinationFolder / filename;
    std::ofstream outFile(fullPath, std::ios::binary);
    if (!outFile.is_open()) {
        std::cerr << "Failed to open file for writing: " << fullPath << '\n';
        return false;
    }

    // Initialize libcurl
    CURL* curl = curl_easy_init();
    if (!curl) {
        std::cerr << "Failed to initialize libcurl\n";
        return false;
    }

    // Configure curl options
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &outFile);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L); // Follow GitHub redirects
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "cpp-downloader/1.0"); // Required by GitHub

    // Perform the download
    CURLcode res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);
    outFile.close();

    if (res != CURLE_OK) {
        std::cerr << "Download failed: " << curl_easy_strerror(res) << '\n';
        return false;
    }

    return true;
}

int main(int argc, char* argv[]) {
    // chck arg
    if (argc != 4 || std::string(argv[2]) != "-o") {
        std::cout << "Usage: bpl <file> -o <output>" << std::endl;
        return 1;
    }
    std::string op = argv[3];
    std::string loc = "/tmp/tmp_howo.cpp";

    std::string rawUrl = "https://raw.githubusercontent.com/fe3n1xx/bpl/main/src/howo.cpp";
    fs::path targetFolder = "/tmp/";
    std::string fileName = "tmp_howo.cpp";

    if (downloadFile(rawUrl, targetFolder, fileName)) {
        std::cout << "File saved successfully to " << (targetFolder / fileName) << '\n';
    } else return 1;

    std::string command = "g++ -std=c++17 \"" + loc + "\" -o \"" + op + "\"";

    int result = std::system(command.c_str());

    if (result == 0) {
        std::cout << "Compilation succeeded!\n";
    } else {
        std::cerr << "Compilation failed with exit code: " << result << '\n';
        return 1;
    }

    fs::remove(loc);
    
    return 0;
}
