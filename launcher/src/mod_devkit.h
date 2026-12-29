#pragma once

#include <algorithm>
#include <cctype>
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

// Standard 32 KB LZF block decoder for Vicious Engine 2 (2FA9C056 CD332E57 -> FAAFFAAF)
inline void DecompressLzfBlock(const uint8_t* src, size_t src_len, size_t limit,
                               std::vector<uint8_t>& out) {
  const size_t start_size = out.size();
  const size_t target_size = start_size + limit;
  size_t i = 0;
  while (i < src_len && out.size() < target_size) {
    const uint8_t ctrl = src[i++];
    if (ctrl < 32) {
      const size_t lit_len = static_cast<size_t>(ctrl) + 1;
      const size_t avail = std::min(lit_len, src_len - i);
      const size_t to_copy = std::min(avail, target_size - out.size());
      out.insert(out.end(), src + i, src + i + to_copy);
      i += lit_len;
    } else {
      size_t len = static_cast<size_t>(ctrl >> 5) + 2;
      int64_t ref = static_cast<int64_t>(out.size() - start_size) -
                    static_cast<int64_t>((ctrl & 31u) << 8) - 1;
      if (len == 9) {
        if (i >= src_len) break;
        len += src[i++];
      }
      if (i >= src_len) break;
      ref -= src[i++];
      if (ref < 0) break;
      const size_t ref_abs = start_size + static_cast<size_t>(ref);
      for (size_t k = 0; k < len && out.size() < target_size; ++k) {
        out.push_back(out[ref_abs + k]);
      }
    }
  }
}

inline bool DecompressVe2File(const std::filesystem::path& path, size_t max_bytes,
                              uint32_t& out_uncomp, uint32_t& out_blocks,
                              std::vector<uint8_t>& out_bytes) {
  out_uncomp = 0;
  out_blocks = 0;
  out_bytes.clear();
  std::ifstream in(path, std::ios::binary | std::ios::ate);
  if (!in.is_open()) return false;
  const auto sz = in.tellg();
  if (sz < 20) return false;
  std::vector<uint8_t> raw(static_cast<size_t>(sz));
  in.seekg(0, std::ios::beg);
  if (!in.read(reinterpret_cast<char*>(raw.data()), sz)) return false;

  if (ReadBE32(raw.data()) != 0x2FA9C056u || ReadBE32(raw.data() + 4) != 0xCD332E57u) {
    return false;
  }
  out_uncomp = ReadBE32(raw.data() + 8);
  out_blocks = ReadBE32(raw.data() + 12);
  if (out_blocks == 0 || 16u + static_cast<size_t>(out_blocks) * 4u > raw.size()) {
    return false;
  }

  const size_t target = (max_bytes > 0) ? std::min<size_t>(out_uncomp, max_bytes)
                                        : static_cast<size_t>(out_uncomp);
  out_bytes.reserve(target);
  for (uint32_t b = 0; b < out_blocks && out_bytes.size() < target; ++b) {
    const size_t off0 = ReadBE32(raw.data() + 16u + static_cast<size_t>(b) * 4u);
    const size_t off1 = (b + 1 < out_blocks)
                            ? ReadBE32(raw.data() + 16u + static_cast<size_t>(b + 1) * 4u)
                            : raw.size();
    if (off0 >= raw.size() || off1 <= off0 || off1 > raw.size()) break;
    const size_t need = std::min<size_t>(32768u, target - out_bytes.size());
    DecompressLzfBlock(raw.data() + off0, off1 - off0, need, out_bytes);
  }
  return !out_bytes.empty();
}

inline std::string ExtractPrimarySymbol(const std::vector<uint8_t>& buf) {
  std::string cur;
  for (size_t i = 0; i < std::min<size_t>(buf.size(), 384u); ++i) {
    const unsigned char ch = buf[i];
    if (ch >= 32 && ch < 127) {
      cur.push_back(static_cast<char>(ch));
    } else {
      if (cur.size() >= 4 && (cur[0] == '$' || cur.find('_') != std::string::npos)) {
        return cur;
      }
      cur.clear();
    }
  }
  return "";
}

inline std::string SanitizeFilename(const std::string& s) {
  std::string out;
  for (char ch : s) {
    if (ch == '$') continue;
    if (std::isalnum(static_cast<unsigned char>(ch)) || ch == '_' || ch == '-') {
      out.push_back(ch);
    }
  }
  return out;
}

// Scans extracted/EntityTemplates, Maps, and RenderConfig (Vicious Engine 2 LZF 32 KB containers)
// and exports a decoded modder index with real $CHAR_* / $SKIN_* / $Lvl_* symbol names.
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

  out << "# Ben 10: Omniverse (Xbox 360) — Vicious Engine 2 Decoded LZF Asset Index\n";
  out << "# Magic: 2FA9C056 CD332E57 (32 KB Block-Chunked LZF -> FAAFFAAF)\n";
  out << "# RelativePath | DiskBytes | UncompressedBytes | Blocks | Symbol\n";

  static constexpr const char* kDirs[] = {"EntityTemplates", "Maps", "RenderConfig", "Games"};
  for (const char* sub : kDirs) {
    const auto dir = extracted_dir / sub;
    if (!std::filesystem::exists(dir, ec)) continue;
    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
      if (!entry.is_regular_file(ec)) continue;
      const auto ext = entry.path().extension().string();
      if (ext != ".et" && ext != ".map" && ext != ".rcfg" && ext != ".gam") continue;
      uint32_t uncomp = 0, blocks = 0;
      std::vector<uint8_t> head;
      std::string sym;
      if (DecompressVe2File(entry.path(), 384, uncomp, blocks, head)) {
        sym = ExtractPrimarySymbol(head);
      }
      const auto rel = std::string(sub) + "/" + entry.path().filename().string();
      out << rel << " | " << entry.file_size(ec) << " | " << uncomp << " | " << blocks
          << " | " << (sym.empty() ? "(unnamed)" : sym) << "\n";
      ++out_count;
    }
  }

  if (out_count == 0) {
    error_out = "Nenhum arquivo .et/.map/.rcfg encontrado em extracted/.";
    return false;
  }
  return out.good();
}

// Decompresses Omniverse LZF 32 KB containers (.et / .map / .loc) into mods_workspace/
inline bool ExtractLzfContainers(const std::filesystem::path& extracted_dir,
                                 const std::filesystem::path& out_dir,
                                 bool extract_et,
                                 bool extract_maps,
                                 bool extract_loc,
                                 size_t& out_count,
                                 std::string& error_out) {
  out_count = 0;
  std::error_code ec;
  if (!std::filesystem::exists(extracted_dir, ec)) {
    error_out = "Pasta extracted/ nao encontrada.";
    return false;
  }
  std::filesystem::create_directories(out_dir, ec);

  auto process_folder = [&](const std::filesystem::path& src_dir,
                            const std::filesystem::path& dst_dir,
                            const std::string& target_ext,
                            bool recursive) {
    if (!std::filesystem::exists(src_dir, ec)) return;
    auto handle_file = [&](const std::filesystem::path& p) {
      if (p.extension().string() != target_ext) return;
      uint32_t uncomp = 0, blocks = 0;
      std::vector<uint8_t> dec;
      if (!DecompressVe2File(p, 0, uncomp, blocks, dec)) return;
      std::filesystem::create_directories(dst_dir, ec);
      const std::string sym = SanitizeFilename(ExtractPrimarySymbol(dec));
      const std::string out_name = sym.empty()
                                       ? (p.filename().string() + ".bin")
                                       : (sym + "_" + p.filename().string() + ".bin");
      std::ofstream ofs(dst_dir / out_name, std::ios::binary | std::ios::trunc);
      if (ofs.is_open()) {
        ofs.write(reinterpret_cast<const char*>(dec.data()),
                  static_cast<std::streamsize>(dec.size()));
        ++out_count;
      }
    };
    if (recursive) {
      for (const auto& e : std::filesystem::recursive_directory_iterator(src_dir, ec)) {
        if (e.is_regular_file(ec)) handle_file(e.path());
      }
    } else {
      for (const auto& e : std::filesystem::directory_iterator(src_dir, ec)) {
        if (e.is_regular_file(ec)) handle_file(e.path());
      }
    }
  };

  if (extract_et) {
    process_folder(extracted_dir / "EntityTemplates", out_dir / "EntityTemplates", ".et", false);
  }
  if (extract_maps) {
    process_folder(extracted_dir / "Maps", out_dir / "Maps", ".map", false);
  }
  if (extract_loc) {
    process_folder(extracted_dir / "EntityTemplates", out_dir / "Localization_ET", ".loc", true);
    process_folder(extracted_dir / "Maps", out_dir / "Localization_Maps", ".loc", true);
  }

  if (out_count == 0) {
    error_out = "Nenhum arquivo LZF encontrado para extrair em extracted/.";
    return false;
  }
  return true;
}

}  // namespace omniverse_devkit
