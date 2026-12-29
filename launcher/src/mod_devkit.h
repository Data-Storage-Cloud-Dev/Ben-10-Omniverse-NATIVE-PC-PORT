#pragma once

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>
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

inline void WriteBE32(uint8_t* p, uint32_t v) {
  p[0] = static_cast<uint8_t>((v >> 24) & 0xFFu);
  p[1] = static_cast<uint8_t>((v >> 16) & 0xFFu);
  p[2] = static_cast<uint8_t>((v >> 8) & 0xFFu);
  p[3] = static_cast<uint8_t>(v & 0xFFu);
}

// Encodes a <=32KB block in valid LZF format (32-byte literal chunks + RLE/back-ref compression)
inline void CompressLzfBlock(const uint8_t* src, size_t len, std::vector<uint8_t>& out) {
  size_t i = 0;
  std::vector<uint8_t> lit;
  lit.reserve(32);
  auto flush_lit = [&]() {
    if (lit.empty()) return;
    out.push_back(static_cast<uint8_t>(lit.size() - 1));
    out.insert(out.end(), lit.begin(), lit.end());
    lit.clear();
  };
  while (i < len) {
    // Simple fast RLE check (back-reference distance = 1) for repeated bytes (zeros, padding)
    if (i > 0 && i + 3 <= len && src[i] == src[i - 1] && src[i + 1] == src[i - 1] &&
        src[i + 2] == src[i - 1]) {
      flush_lit();
      size_t run = 3;
      const size_t max_run = std::min<size_t>(264, len - i);
      while (run < max_run && src[i + run] == src[i - 1]) ++run;
      if (run - 2 < 7) {
        out.push_back(static_cast<uint8_t>((run - 2) << 5));
        out.push_back(0x00);
      } else {
        out.push_back(static_cast<uint8_t>(7u << 5));
        out.push_back(static_cast<uint8_t>(run - 9));
        out.push_back(0x00);
      }
      i += run;
      continue;
    }
    lit.push_back(src[i++]);
    if (lit.size() == 32) flush_lit();
  }
  flush_lit();
}

inline bool CompressVe2File(const std::vector<uint8_t>& raw, const std::filesystem::path& out_path) {
  if (raw.empty()) return false;
  constexpr size_t kBlk = 32768u;
  const uint32_t nblk = static_cast<uint32_t>((raw.size() + kBlk - 1) / kBlk);
  const size_t hdr_sz = 16u + static_cast<size_t>(nblk) * 4u;

  std::vector<uint32_t> offsets(nblk, 0);
  std::vector<uint8_t> payload;
  payload.reserve(raw.size());

  for (uint32_t b = 0; b < nblk; ++b) {
    offsets[b] = static_cast<uint32_t>(hdr_sz + payload.size());
    const size_t start = static_cast<size_t>(b) * kBlk;
    const size_t chunk = std::min<size_t>(kBlk, raw.size() - start);
    CompressLzfBlock(raw.data() + start, chunk, payload);
  }

  std::vector<uint8_t> file_buf(hdr_sz + payload.size(), 0);
  WriteBE32(file_buf.data() + 0, 0x2FA9C056u);
  WriteBE32(file_buf.data() + 4, 0xCD332E57u);
  WriteBE32(file_buf.data() + 8, static_cast<uint32_t>(raw.size()));
  WriteBE32(file_buf.data() + 12, nblk);
  for (uint32_t b = 0; b < nblk; ++b) {
    WriteBE32(file_buf.data() + 16u + static_cast<size_t>(b) * 4u, offsets[b]);
  }
  std::copy(payload.begin(), payload.end(), file_buf.begin() + static_cast<std::ptrdiff_t>(hdr_sz));

  std::error_code ec;
  if (out_path.has_parent_path()) std::filesystem::create_directories(out_path.parent_path(), ec);
  std::ofstream ofs(out_path, std::ios::binary | std::ios::trunc);
  if (!ofs.is_open()) return false;
  ofs.write(reinterpret_cast<const char*>(file_buf.data()),
            static_cast<std::streamsize>(file_buf.size()));
  return ofs.good();
}

// Repacks edited .bin files from mods_workspace/extracted_lzf/ back into valid VE2 LZF containers in mods/ov_lzf_repack/
inline bool RepackLzfWorkspaceToMod(const std::filesystem::path& workspace_lzf_dir,
                                    const std::filesystem::path& mods_dir,
                                    size_t& out_count, std::string& error_out) {
  out_count = 0;
  std::error_code ec;
  if (!std::filesystem::exists(workspace_lzf_dir, ec)) {
    error_out = "Pasta mods_workspace/extracted_lzf/ nao encontrada. Extraia os arquivos LZF primeiro.";
    return false;
  }
  const auto mod_root = mods_dir / "ov_lzf_repack";
  auto extract_hex_target = [](const std::string& fname, const std::string& ext) -> std::string {
    const std::string suffix = ext + ".bin";
    if (fname.size() <= suffix.size() ||
        fname.compare(fname.size() - suffix.size(), suffix.size(), suffix) != 0) {
      return "";
    }
    const std::string stem = fname.substr(0, fname.size() - suffix.size());
    const size_t us = stem.rfind('_');
    const std::string hash = (us != std::string::npos) ? stem.substr(us + 1) : stem;
    if (hash.size() != 16) return "";
    return hash + ext;
  };

  for (const auto& [sub, ext] : std::vector<std::pair<std::string, std::string>>{
           {"EntityTemplates", ".et"}, {"Maps", ".map"}}) {
    const auto src_sub = workspace_lzf_dir / sub;
    if (!std::filesystem::exists(src_sub, ec)) continue;
    for (const auto& entry : std::filesystem::directory_iterator(src_sub, ec)) {
      if (!entry.is_regular_file(ec)) continue;
      const auto target_name = extract_hex_target(entry.path().filename().string(), ext);
      if (target_name.empty()) continue;
      std::ifstream ifs(entry.path(), std::ios::binary | std::ios::ate);
      if (!ifs.is_open()) continue;
      const auto sz = ifs.tellg();
      if (sz <= 0) continue;
      std::vector<uint8_t> raw(static_cast<size_t>(sz));
      ifs.seekg(0, std::ios::beg);
      if (!ifs.read(reinterpret_cast<char*>(raw.data()), sz)) continue;
      if (CompressVe2File(raw, mod_root / sub / target_name)) {
        ++out_count;
      }
    }
  }
  if (out_count == 0) {
    error_out = "Nenhum arquivo .et.bin / .map.bin encontrado em mods_workspace/extracted_lzf/.";
    return false;
  }
  std::ofstream mfs(mod_root / "mod.json", std::ios::trunc);
  mfs << "{\n"
      << "  \"name\": \"[LZF Repack] Mods Customizados Omniverse\",\n"
      << "  \"author\": \"Omniverse Dev Kit (LZF 32 KB)\",\n"
      << "  \"version\": \"1.0.0\",\n"
      << "  \"description\": \"Pacote gerado automaticamente a partir de " << out_count
      << " arquivo(s) .bin editados.\"\n"
      << "}\n";
  return true;
}

inline bool ParseHexGuidBE64(const std::string& filename, uint8_t out_guid[8]) {
  std::string stem = filename;
  if (stem.size() >= 3 && stem.substr(stem.size() - 3) == ".et") {
    stem = stem.substr(0, stem.size() - 3);
  }
  if (stem.size() != 16) return false;
  for (size_t i = 0; i < 8; ++i) {
    const char hi = stem[i * 2];
    const char lo = stem[i * 2 + 1];
    auto hex_val = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'a' && c <= 'f') return c - 'a' + 10;
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      return -1;
    };
    const int hv = hex_val(hi);
    const int lv = hex_val(lo);
    if (hv < 0 || lv < 0) return false;
    out_guid[i] = static_cast<uint8_t>((hv << 4) | lv);
  }
  return true;
}

// Decompresses a VE2 LZF .et template, patches its embedded BE64 GUID at offset 0x28
// to match dst_et, and recompresses cleanly into out_path (preserves template lookup integrity).
inline bool SwapEntityTemplateWithGuidFix(const std::filesystem::path& src_path,
                                          const std::string& dst_et,
                                          const std::filesystem::path& out_path,
                                          std::string& error_out) {
  uint8_t dst_guid[8]{};
  if (!ParseHexGuidBE64(dst_et, dst_guid)) {
    error_out = "Nome de arquivo destino invalido (esperado 16 hex + .et): " + dst_et;
    return false;
  }
  uint32_t uncomp = 0, blocks = 0;
  std::vector<uint8_t> dec;
  if (!DecompressVe2File(src_path, 0, uncomp, blocks, dec)) {
    error_out = "Falha ao descomprimir LZF de: " + src_path.filename().string();
    return false;
  }
  if (dec.size() < 0x30u || ReadBE32(dec.data()) != 0xFAAFFAAFu) {
    error_out = "Cabecalho FAAFFAAF invalido em: " + src_path.filename().string();
    return false;
  }
  std::memcpy(dec.data() + 0x28u, dst_guid, 8u);
  if (!CompressVe2File(dec, out_path)) {
    error_out = "Falha ao recomprimir LZF para: " + dst_et;
    return false;
  }
  return true;
}

struct PlayableCharSwapEntry {
  const char* label;
  const char* et_file;
};

inline const std::vector<PlayableCharSwapEntry>& GetPlayableCharCatalog() {
  static const std::vector<PlayableCharSwapEntry> kCatalog = {
      {"Feedback", "FD7FCA8705F1D671.et"},
      {"Gravattack", "F9C2A4F65CC383F7.et"},
      {"Bloxx", "E6F065615E92EEB2.et"},
      {"Shocksquatch", "C7379DFD4A7BFE15.et"},
      {"Heatblast", "50D991D5E96FF30D.et"},
      {"XLR8", "FAA3A04D14AC74E1.et"},
      {"Diamondhead", "32D3E603FB29BCB9.et"},
      {"Cannonbolt", "005CB51EBC0EF6A2.et"},
      {"Arctiguana", "1B3A70C3C731EC84.et"},
      {"Eye Guy", "5F9EB8AD29B7B844.et"},
      {"Wildmutt", "865CB6A2BC9816F6.et"},
      {"Wildvine", "91FC4C915B0DBE44.et"},
      {"Four Arms", "BD87362B73748C95.et"},
      {"Debug Arctiguana ($TEST)", "A761B1AEC7263828.et"},
  };
  return kCatalog;
}

// 1-Click Young <-> Teen Skin Swap mod generator (only the 6 safe $SKIN_* pairs with GUID patch)
inline bool GenerateYoungTeenSkinSwapMod(const std::filesystem::path& extracted_dir,
                                         const std::filesystem::path& mods_dir,
                                         std::string& error_out) {
  std::error_code ec;
  const auto et_src = extracted_dir / "EntityTemplates";
  if (!std::filesystem::exists(et_src, ec)) {
    error_out = "Pasta extracted/EntityTemplates nao encontrada.";
    return false;
  }
  const auto mod_dir = mods_dir / "ov_skin_swap_young_teen";
  const auto et_dst = mod_dir / "EntityTemplates";
  std::filesystem::create_directories(et_dst, ec);

  // Only swap the 6 matching $SKIN_* pairs (do NOT swap $CHAR_Ben_Teen <-> $CHAR_Ben_Young
  // because their skeletons and player controllers differ).
  static constexpr std::pair<const char*, const char*> kPairs[] = {
      {"D55BF0CD3292478E.et", "DA2132E972B33DC5.et"},  // $SKIN_Cannonbolt Teen <-> Young
      {"95EE6E27B3D7153D.et", "726CE8716CEEEE0F.et"},  // $SKIN_Arctiguana Teen <-> Young
      {"F027765FE955EE50.et", "B6C94CF9D24C8B31.et"},  // $SKIN_Diamondhead Teen <-> Young
      {"C3FB505FCFAF0AAC.et", "AE8B81C57CCDCFCA.et"},  // $SKIN_Wildmutt Teen <-> Young
      {"CD740E178041A9F8.et", "31B2B348F8F98765.et"},  // $SKIN_Wildvine Teen <-> Young
      {"8C1A18FE4CD230EA.et", "5E5A464516DD7BFE.et"},  // $SKIN_FourArms Teen <-> Young
  };
  size_t copied = 0;
  for (const auto& [a, b] : kPairs) {
    if (std::filesystem::exists(et_src / a, ec) && std::filesystem::exists(et_src / b, ec)) {
      std::string err1, err2;
      if (SwapEntityTemplateWithGuidFix(et_src / a, b, et_dst / b, err1) &&
          SwapEntityTemplateWithGuidFix(et_src / b, a, et_dst / a, err2)) {
        ++copied;
      }
    }
  }
  if (copied == 0) {
    error_out = "Nenhum par de skins Teen/Young encontrado em extracted/EntityTemplates/.";
    return false;
  }
  std::ofstream mfs(mod_dir / "mod.json", std::ios::trunc);
  mfs << "{\n"
      << "  \"name\": \"[Skin Swap] Aliens Young <-> Teen (GUID Fix)\",\n"
      << "  \"author\": \"Omniverse Dev Kit\",\n"
      << "  \"version\": \"1.0.3\",\n"
      << "  \"description\": \"Troca os 6 pares $SKIN_* Young <-> Teen com correcao automatica de GUID BE64.\"\n"
      << "}\n";
  return true;
}

// 1-Click Playable $CHAR_* swap mod generator with automatic BE64 GUID patching
inline bool GenerateOmniverseCharSwapMod(const std::filesystem::path& extracted_dir,
                                         const std::filesystem::path& mods_dir,
                                         const std::string& mod_folder,
                                         const std::string& display_name,
                                         const std::string& src_et,
                                         const std::string& dst_et,
                                         std::string& error_out) {
  std::error_code ec;
  const auto src_path = extracted_dir / "EntityTemplates" / src_et;
  if (!std::filesystem::exists(src_path, ec)) {
    error_out = "Arquivo fonte nao encontrado: EntityTemplates/" + src_et;
    return false;
  }
  const auto mod_dir = mods_dir / mod_folder;
  std::filesystem::create_directories(mod_dir / "EntityTemplates", ec);
  if (!SwapEntityTemplateWithGuidFix(src_path, dst_et, mod_dir / "EntityTemplates" / dst_et,
                                     error_out)) {
    return false;
  }
  std::ofstream mfs(mod_dir / "mod.json", std::ios::trunc);
  mfs << "{\n"
      << "  \"name\": \"" << display_name << "\",\n"
      << "  \"author\": \"Omniverse Dev Kit\",\n"
      << "  \"version\": \"1.0.3\",\n"
      << "  \"description\": \"Swap jogavel nao-destrutivo com GUID corrigido: " << src_et
      << " -> " << dst_et << ".\"\n"
      << "}\n";
  return true;
}

// Exports readable ASCII/UTF-8 strings from decompressed .loc files to CSV for PT-BR translation
inline bool ExportLocStringsCsv(const std::filesystem::path& extracted_dir,
                                const std::filesystem::path& out_csv,
                                size_t& out_strings, std::string& error_out) {
  out_strings = 0;
  std::error_code ec;
  if (out_csv.has_parent_path()) std::filesystem::create_directories(out_csv.parent_path(), ec);
  std::ofstream ofs(out_csv, std::ios::trunc);
  if (!ofs.is_open()) {
    error_out = "Falha ao criar CSV de traducao.";
    return false;
  }
  ofs << "File,OffsetHex,OriginalText,TranslatedPTBR\n";
  for (const char* sub : {"EntityTemplates", "Maps"}) {
    const auto dir = extracted_dir / sub;
    if (!std::filesystem::exists(dir, ec)) continue;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(dir, ec)) {
      if (!entry.is_regular_file(ec) || entry.path().extension().string() != ".loc") continue;
      uint32_t uncomp = 0, blocks = 0;
      std::vector<uint8_t> dec;
      if (!DecompressVe2File(entry.path(), 65536, uncomp, blocks, dec)) continue;
      std::string cur;
      size_t start_off = 0;
      for (size_t i = 0; i < dec.size(); ++i) {
        const unsigned char c = dec[i];
        if (c >= 32 && c < 127 && c != '"') {
          if (cur.empty()) start_off = i;
          cur.push_back(static_cast<char>(c));
        } else {
          if (cur.size() >= 6 && cur.find(' ') != std::string::npos) {
            ofs << entry.path().filename().string() << ",0x" << std::hex << start_off << std::dec
                << ",\"" << cur << "\",\"\"\n";
            ++out_strings;
          }
          cur.clear();
        }
      }
    }
  }
  if (out_strings == 0) {
    error_out = "Nenhuma string encontrada nos arquivos .loc.";
    return false;
  }
  return true;
}

}  // namespace omniverse_devkit
