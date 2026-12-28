#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <string>
#include <vector>

namespace omniverse_devkit {

inline uint32_t ReadBE32(const uint8_t* p) {
  return (static_cast<uint32_t>(p[0]) << 24) | (static_cast<uint32_t>(p[1]) << 16) |
         (static_cast<uint32_t>(p[2]) << 8) | static_cast<uint32_t>(p[3]);
}

// Scans extracted/EntityTemplates, Maps, and RenderConfig (Vicious Engine 2 compressed containers)
// and exports a clean modder index showing compressed vs uncompressed sizes and chunk counts.
inline bool ExportAssetIndex(const std::filesystem::path& extracted_dir,
                             const std::filesystem::path& out_txt, size_t& out_count,
                             std::string& error_out) {
  out_count = 0;
  std::error_code ec;
  if (!std::filesystem::exists(extracted_dir, ec)) {
    error_out = "Pasta extracted/ nao encontrada.";
    return false;
  }
  if (out_txt.has_parent_path()) {
    std::filesystem::create_directories(out_txt.parent_path(), ec);
  }
  std::ofstream out(out_txt, std::ios::trunc);
  if (!out.is_open()) {
    error_out = "Falha ao criar arquivo de indice.";
    return false;
  }

  out << "# Ben 10: Omniverse (Xbox 360) — Vicious Engine 2 Asset Index\n";
  out << "# Magic: 2FA9C056 CD332E57 (Chunked Container)\n";
  out << "# RelativePath | DiskBytes | UncompressedBytes | Chunks\n";

  static constexpr const char* kDirs[] = {"EntityTemplates", "Maps", "RenderConfig", "Games"};
  for (const char* sub : kDirs) {
    const auto dir = extracted_dir / sub;
    if (!std::filesystem::exists(dir, ec)) {
      continue;
    }
    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
      if (!entry.is_regular_file(ec)) {
        continue;
      }
      const auto ext = entry.path().extension().string();
      if (ext != ".et" && ext != ".map" && ext != ".rcfg" && ext != ".gam") {
        continue;
      }
      uint8_t hdr[24]{};
      std::ifstream in(entry.path(), std::ios::binary);
      if (!in.is_open()) {
        continue;
      }
      in.read(reinterpret_cast<char*>(hdr), sizeof(hdr));
      if (in.gcount() < 16) {
        continue;
      }
      const uint32_t m0 = ReadBE32(hdr);
      const uint32_t m1 = ReadBE32(hdr + 4);
      const uint32_t uncomp = (m0 == 0x2FA9C056u && m1 == 0xCD332E57u) ? ReadBE32(hdr + 8) : 0u;
      const uint32_t chunks = (m0 == 0x2FA9C056u && m1 == 0xCD332E57u) ? ReadBE32(hdr + 12) : 0u;
      const auto rel = std::string(sub) + "/" + entry.path().filename().string();
      out << rel << " | " << entry.file_size(ec) << " | " << uncomp << " | " << chunks << "\n";
      ++out_count;
    }
  }

  if (out_count == 0) {
    error_out = "Nenhum arquivo .et/.map/.rcfg encontrado em extracted/.";
    return false;
  }
  return out.good();
}

}  // namespace omniverse_devkit
