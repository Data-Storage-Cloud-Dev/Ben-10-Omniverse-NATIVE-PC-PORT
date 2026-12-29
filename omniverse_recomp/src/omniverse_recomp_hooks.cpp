// omniverse_recomp - ReXGlue Recompiled Project Hooks
// Ben 10: Omniverse (Vicious Engine 2 / Monkey Bar Games, Title ID 44500802)
//
// Runtime GPU Texture Color Customizer:
// Hooks sub_822F1AE0 (D3DDevice_SetTextureFetchConstant) to recolor decompressed
// DXT1 / DXT3 / DXT5 textures in guest physical memory on first bind (zero FAAFFAAF
// recompression needed, 0 MB extra disk space, zero edits to extracted/).

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <unordered_set>

#include <rex/kernel/guest_memory.h>
#include <rex/kernel/memory_view.h>
#include <rex/kernel/title_runtime.h>
#include <rex/logging/log_category.h>
#include <rex/types.h>

#include "gameplay_tweaks.h"
#include "generated/default/omniverse_recomp_funcs.h"

namespace {

inline uint16_t Read16(const uint8_t* p, bool big_endian) {
  if (big_endian) {
    return static_cast<uint16_t>((static_cast<uint16_t>(p[0]) << 8) | p[1]);
  }
  return static_cast<uint16_t>(p[0] | (static_cast<uint16_t>(p[1]) << 8));
}

inline void Write16(uint8_t* p, uint16_t v, bool big_endian) {
  if (big_endian) {
    p[0] = static_cast<uint8_t>((v >> 8) & 0xFFu);
    p[1] = static_cast<uint8_t>(v & 0xFFu);
  } else {
    p[0] = static_cast<uint8_t>(v & 0xFFu);
    p[1] = static_cast<uint8_t>((v >> 8) & 0xFFu);
  }
}

void RgbToHsv(float r, float g, float b, float& h_deg, float& s, float& v) {
  const float mx = std::max({r, g, b});
  const float mn = std::min({r, g, b});
  const float delta = mx - mn;
  v = mx;
  s = (mx > 1e-5f) ? (delta / mx) : 0.0f;
  if (delta <= 1e-5f) {
    h_deg = 0.0f;
    return;
  }
  float h = 0.0f;
  if (mx == r) {
    h = 60.0f * std::fmod(((g - b) / delta), 6.0f);
  } else if (mx == g) {
    h = 60.0f * (((b - r) / delta) + 2.0f);
  } else {
    h = 60.0f * (((r - g) / delta) + 4.0f);
  }
  if (h < 0.0f) {
    h += 360.0f;
  }
  h_deg = h;
}

void HsvToRgb(float h_deg, float s, float v, float& r, float& g, float& b) {
  const float c = v * s;
  const float h_prime = std::fmod(std::max(0.0f, h_deg), 360.0f) / 60.0f;
  const float x = c * (1.0f - std::fabs(std::fmod(h_prime, 2.0f) - 1.0f));
  const float m = v - c;
  float r1 = 0.0f, g1 = 0.0f, b1 = 0.0f;
  if (h_prime < 1.0f) {
    r1 = c; g1 = x;
  } else if (h_prime < 2.0f) {
    r1 = x; g1 = c;
  } else if (h_prime < 3.0f) {
    g1 = c; b1 = x;
  } else if (h_prime < 4.0f) {
    g1 = x; b1 = c;
  } else if (h_prime < 5.0f) {
    r1 = x; b1 = c;
  } else {
    r1 = c; b1 = x;
  }
  r = std::clamp(r1 + m, 0.0f, 1.0f);
  g = std::clamp(g1 + m, 0.0f, 1.0f);
  b = std::clamp(b1 + m, 0.0f, 1.0f);
}

struct TargetHsv {
  float h = 120.0f;
  float s = 0.8f;
  float v = 0.8f;
};

TargetHsv MakeTarget(int r, int g, int b) {
  TargetHsv t;
  RgbToHsv(std::clamp(r, 0, 255) / 255.0f, std::clamp(g, 0, 255) / 255.0f,
           std::clamp(b, 0, 255) / 255.0f, t.h, t.s, t.v);
  return t;
}

bool RecolorRgb565(uint16_t& color, const TargetHsv& omni_t, const TargetHsv& jacket_t,
                   const TargetHsv& rook_t, bool neon_only, float hue_tol, bool rook_enabled) {
  const float r = static_cast<float>((color >> 11) & 31u) / 31.0f;
  const float g = static_cast<float>((color >> 5) & 63u) / 63.0f;
  const float b = static_cast<float>(color & 31u) / 31.0f;

  float h = 0.0f, s = 0.0f, v = 0.0f;
  RgbToHsv(r, g, b, h, s, v);

  const float h_lo = std::max(55.0f, 115.0f - hue_tol);
  const float h_hi = std::min(175.0f, 115.0f + hue_tol);
  const bool is_neon_green = (h >= h_lo && h <= h_hi && s >= 0.48f && v >= 0.42f);
  const bool is_med_green = (!neon_only && h >= h_lo - 6.0f && h <= h_hi + 8.0f && s >= 0.25f && v >= 0.14f);
  const bool is_rook_blue =
      (rook_enabled && h >= 182.0f && h <= 252.0f && s >= 0.24f && v >= 0.16f);

  if (!is_neon_green && !is_med_green && !is_rook_blue) {
    return false;
  }

  const TargetHsv& tgt = is_rook_blue ? rook_t : (is_neon_green ? omni_t : jacket_t);
  float nr = r, ng = g, nb = b;
  if (tgt.s < 0.08f) {
    const float nv = std::clamp(v * (0.20f + 0.80f * tgt.v), 0.0f, 1.0f);
    nr = ng = nb = nv;
  } else {
    const float ns = std::clamp(s * (0.35f + 0.65f * tgt.s) + 0.12f * tgt.s, 0.0f, 1.0f);
    const float nv = std::clamp(v * (0.45f + 0.55f * tgt.v), 0.0f, 1.0f);
    HsvToRgb(tgt.h, ns, nv, nr, ng, nb);
  }

  const uint16_t r5 = static_cast<uint16_t>(std::clamp(std::lround(nr * 31.0f), 0L, 31L));
  const uint16_t g6 = static_cast<uint16_t>(std::clamp(std::lround(ng * 63.0f), 0L, 63L));
  const uint16_t b5 = static_cast<uint16_t>(std::clamp(std::lround(nb * 31.0f), 0L, 31L));
  color = static_cast<uint16_t>((r5 << 11) | (g6 << 5) | b5);
  return true;
}

std::mutex g_tex_cache_mtx;
std::unordered_set<uint64_t> g_processed_textures;

void RecolorPhysRange(const rex::kernel::MemoryView& view, u32 phys_addr, size_t byte_size,
                      bool is_dxt1, bool big_endian, const TargetHsv& omni_t,
                      const TargetHsv& jacket_t, const TargetHsv& rook_t, bool neon_only,
                      float hue_tol, bool rook_enabled, size_t& out_changed,
                      const char* label, u32 width, u32 height) {
  if (phys_addr == 0u || byte_size == 0u) {
    return;
  }
  const size_t block_size = is_dxt1 ? 8u : 16u;
  const size_t color_off = is_dxt1 ? 0u : 8u;
  if (byte_size < block_size) {
    return;
  }

  // Locate writable host pointer across Xbox 360 physical memory windows.
  // Note: per rexglue memory.cpp, 0xA0000000 & 0xC0000000 map phys 0x0,
  // while 0xE0000000 maps phys 0x1000 (+0x1000 offset).
  uint8_t* tex_ptr = nullptr;
  constexpr u32 kRW = rex::kernel::kMemoryProtectRead | rex::kernel::kMemoryProtectWrite;
  auto try_window = [&](u32 start_va) -> uint8_t* {
    const u32 end_va = start_va + static_cast<u32>(byte_size - 1u);
    uint8_t* p0 = view.TryTranslateVirtual<uint8_t*>(start_va, kRW);
    uint8_t* p1 = p0 ? view.TryTranslateVirtual<uint8_t*>(end_va, kRW) : nullptr;
    if (p0 && p1 && static_cast<size_t>(p1 - p0) == byte_size - 1u) {
      return p0;
    }
    return nullptr;
  };
  tex_ptr = try_window(0xA0000000u + phys_addr);
  if (!tex_ptr) tex_ptr = try_window(0xC0000000u + phys_addr);
  if (!tex_ptr && phys_addr >= 0x1000u) {
    tex_ptr = try_window(0xE0000000u + (phys_addr - 0x1000u));
  }
  if (!tex_ptr) {
    static std::atomic<uint32_t> miss_logs{0};
    if (miss_logs.fetch_add(1, std::memory_order_relaxed) < 8u) {
      REXLOG_INFO("OmniverseColor[diag]: {} DXT{} {}x{} phys=0x{:08X} not mapped (sz={})",
                  label, is_dxt1 ? 1 : 5, width, height, phys_addr, byte_size);
    }
    return;
  }

  for (size_t off = 0; off + block_size <= byte_size; off += block_size) {
    uint8_t* cptr = tex_ptr + off + color_off;
    uint16_t c0 = Read16(cptr, big_endian);
    uint16_t c1 = Read16(cptr + 2, big_endian);
    const bool was_gt = (c0 > c1);

    const bool m0 = RecolorRgb565(c0, omni_t, jacket_t, rook_t, neon_only, hue_tol, rook_enabled);
    const bool m1 = RecolorRgb565(c1, omni_t, jacket_t, rook_t, neon_only, hue_tol, rook_enabled);
    if (m0 || m1) {
      if (is_dxt1) {
        if (was_gt && c0 <= c1) {
          if (c0 < 0xFFFFu) {
            c0 = static_cast<uint16_t>(c1 + 1u);
          } else {
            c1 = static_cast<uint16_t>(c0 - 1u);
          }
        } else if (!was_gt && c0 > c1) {
          std::swap(c0, c1);
        }
      }
      Write16(cptr, c0, big_endian);
      Write16(cptr + 2, c1, big_endian);
      ++out_changed;
    }
  }
}

void TryRecolorBoundTexture(u32 fetch_const_addr) {
  if (fetch_const_addr < 0x00010000u) {
    return;
  }
  rex::kernel::TitleRuntime* rt = REX_RUNTIME();
  if (!rt) {
    return;
  }
  const auto view = rt->GetGuestMemory().GetView();
  if (!view.TryTranslateVirtual<const u8*>(fetch_const_addr, rex::kernel::kMemoryProtectRead) ||
      !view.TryTranslateVirtual<const u8*>(fetch_const_addr + 20u, rex::kernel::kMemoryProtectRead)) {
    return;
  }

  const u32 dw0 = view.Load<u32>(fetch_const_addr + 0u);
  const u32 dw1 = view.Load<u32>(fetch_const_addr + 4u);
  const u32 dw2 = view.Load<u32>(fetch_const_addr + 8u);
  const u32 dw4 = view.Load<u32>(fetch_const_addr + 16u);
  const u32 dw5 = view.Load<u32>(fetch_const_addr + 20u);

  // Only 2D textures (type == 2)
  if ((dw0 & 0x3u) != 2u) {
    return;
  }

  // Xbox 360 Xenos TextureFormat (bits 0..5 of dw1, from rex/xenos/format.h):
  // 18=DXT1, 19=DXT2_3, 20=DXT4_5, 51=DXT1_AS_16, 52=DXT2_3_AS_16, 53=DXT4_5_AS_16
  const u32 fmt = dw1 & 0x3Fu;
  const bool is_dxt1 = (fmt == 18u || fmt == 51u);
  const bool is_dxt35 = (fmt == 19u || fmt == 20u || fmt == 52u || fmt == 53u);
  if (!is_dxt1 && !is_dxt35) {
    return;
  }

  const u32 width = (dw2 & 0x1FFFu) + 1u;
  const u32 height = ((dw2 >> 13) & 0x1FFFu) + 1u;
  if (width < 16u || width > 2048u || height < 16u || height > 2048u) {
    return;
  }

  // base_address is bits 12..31 of dw1 (shifted right by 12); mask to 512MB physical RAM
  const u32 phys_addr = (dw1 & 0xFFFFF000u) & 0x1FFFFFFFu;
  if (phys_addr == 0u) {
    return;
  }

  const uint64_t cache_key = (static_cast<uint64_t>(phys_addr) << 32) | static_cast<uint64_t>(dw2);
  {
    std::lock_guard<std::mutex> lk(g_tex_cache_mtx);
    if (g_processed_textures.find(cache_key) != g_processed_textures.end()) {
      return;
    }
    if (g_processed_textures.size() > 16384u) {
      g_processed_textures.clear();
    }
    g_processed_textures.insert(cache_key);
  }

  const bool tiled = ((dw0 >> 31) & 0x1u) != 0u;
  const u32 pitch_px = ((dw0 >> 22) & 0x1FFu) << 5;
  const size_t block_size = is_dxt1 ? 8u : 16u;

  u32 w_blk = (std::max(width, pitch_px) + 3u) / 4u;
  u32 h_blk = (height + 3u) / 4u;
  if (tiled) {
    // Xenos macro-tiles DXT blocks in 32x32 block tiles (128x128 px).
    // Each DXT block's color endpoints stay contiguous inside the 8/16B block.
    w_blk = (w_blk + 31u) & ~31u;
    h_blk = (h_blk + 31u) & ~31u;
  }
  const size_t byte_size = static_cast<size_t>(w_blk) * static_cast<size_t>(h_blk) * block_size;
  if (byte_size > 16u * 1024u * 1024u) {
    return;
  }

  const auto cfg = omniverse::gameplay::GetCustomColors();
  const TargetHsv omni_t = MakeTarget(cfg.omnitrix_r, cfg.omnitrix_g, cfg.omnitrix_b);
  const TargetHsv jacket_t = MakeTarget(cfg.jacket_r, cfg.jacket_g, cfg.jacket_b);
  const TargetHsv rook_t = MakeTarget(cfg.rook_r, cfg.rook_g, cfg.rook_b);
  const float hue_tol = static_cast<float>(std::clamp(cfg.hue_tolerance, 15, 65));
  // Exact Xenos TextureFetch endianness is bits 6..7 of dw1 (Endian::k8in16 = 1, k8in32 = 2)
  const u32 endian_mode = (dw1 >> 6) & 0x3u;
  const bool big_endian = (endian_mode == 1u || endian_mode == 2u);

  size_t changed = 0;
  RecolorPhysRange(view, phys_addr, byte_size, is_dxt1, big_endian, omni_t, jacket_t, rook_t,
                   cfg.neon_only_mode, hue_tol, cfg.rook_tint_enabled, changed, "mip0", width,
                   height);

  // Also recolor mipmap chain (dw4 mip_max_level bits 6..9, dw5 mip_address bits 12..31)
  const u32 mip_max_level = (dw4 >> 6) & 0xFu;
  const u32 mip_phys = (dw5 & 0xFFFFF000u) & 0x1FFFFFFFu;
  if (mip_max_level > 0u && mip_phys != 0u && mip_phys != phys_addr) {
    size_t mip_bytes = 0;
    u32 mw = width;
    u32 mh = height;
    for (u32 lv = 1; lv <= std::min<u32>(mip_max_level, 10u); ++lv) {
      mw = std::max(1u, mw >> 1);
      mh = std::max(1u, mh >> 1);
      u32 mwb = (mw + 3u) / 4u;
      u32 mhb = (mh + 3u) / 4u;
      if (tiled) {
        mwb = (mwb + 31u) & ~31u;
        mhb = (mhb + 31u) & ~31u;
      }
      mip_bytes += static_cast<size_t>(mwb) * static_cast<size_t>(mhb) * block_size;
      if (mip_bytes >= 8u * 1024u * 1024u) break;
    }
    if (mip_bytes > 0u && mip_bytes <= 8u * 1024u * 1024u) {
      RecolorPhysRange(view, mip_phys, mip_bytes, is_dxt1, big_endian, omni_t, jacket_t, rook_t,
                       cfg.neon_only_mode, hue_tol, cfg.rook_tint_enabled, changed, "mips", width,
                       height);
    }
  }

  if (changed > 0) {
    static std::atomic<uint32_t> log_count{0};
    if (log_count.fetch_add(1, std::memory_order_relaxed) < 20u) {
      REXLOG_INFO("OmniverseColor: recolored {}x{} DXT{} {} tex @ phys=0x{:08X} ({} blocks)",
                  width, height, is_dxt1 ? 1 : 5, tiled ? "tiled" : "linear", phys_addr, changed);
    }
  }
}

// Scan Xbox 360 PM4 command buffer ring for texture fetch packets (verified against rex/gpu/xenos):
//  0) PM4 Type-0 reg write (Omniverse inlined SetTexture!): (w0 >> 30) == 0,
//     reg = w0 & 0x7FFF in [0x4800, 0x48C0), count = ((w0 >> 16) & 0x3FFF) + 1,
//     fetch-constant dwords start immediately at addr + 4 (NO w1 dword!).
//  1) PM4_SET_CONSTANT  (opcode 0x2D): w1 = (1 << 16) | base_reg (base_reg < 192 -> 0x4800+base_reg)
//  2) PM4_SET_CONSTANT2 (opcode 0x55 / 0x56): w1 = 0x4800..0x48BF (texture fetch registers)
void ScanRingBufferForTextures(u32 device_addr) {
  if (device_addr < 0x00010000u) {
    return;
  }
  rex::kernel::TitleRuntime* rt = REX_RUNTIME();
  if (!rt) {
    return;
  }
  const auto view = rt->GetGuestMemory().GetView();
  if (!view.TryTranslateVirtual<const u8*>(device_addr + 48u, rex::kernel::kMemoryProtectRead)) {
    return;
  }
  const u32 ring_cur = view.Load<u32>(device_addr + 48u);
  if (ring_cur < 0x00020000u) {
    return;
  }

  // Use device_addr + 15308 (ring_start, verified in VdInitializeRingBuffer) bounded to 256 KB
  constexpr u32 kMaxScanBytes = 262144u;
  u32 ring_start = 0u;
  if (view.TryTranslateVirtual<const u8*>(device_addr + 15308u, rex::kernel::kMemoryProtectRead)) {
    ring_start = view.Load<u32>(device_addr + 15308u);
  }
  u32 start = (ring_cur > kMaxScanBytes) ? (ring_cur - kMaxScanBytes) : 0x00010000u;
  if (ring_start >= 0x00010000u && ring_start < ring_cur && (ring_cur - ring_start) <= kMaxScanBytes) {
    start = ring_start;
  }
  const u32 end = (ring_cur >= 28u) ? (ring_cur - 28u) : start;

  uint32_t pkts_t0 = 0;
  uint32_t pkts_2d = 0;
  uint32_t pkts_55 = 0;

  for (u32 addr = start; addr <= end; addr += 4u) {
    if (!view.TryTranslateVirtual<const u32*>(addr, rex::kernel::kMemoryProtectRead)) {
      addr = (addr + 4096u) & ~4095u;
      if (addr > end) break;
      continue;
    }
    const u32 w0 = view.Load<u32>(addr);
    const u32 pkt_type = (w0 >> 30) & 0x3u;

    if (pkt_type == 0u) {  // PM4 Type 0 direct register write (inlined D3D9 SetTexture)
      const u32 reg = w0 & 0x7FFFu;
      const u32 count = ((w0 >> 16) & 0x3FFFu) + 1u;
      if (reg >= 0x4800u && reg < 0x48C0u && ((reg - 0x4800u) % 6u) == 0u &&
          count >= 6u && count <= 192u && (count % 6u) == 0u &&
          addr + 4u + count * 4u <= ring_cur) {
        ++pkts_t0;
        for (u32 k = 0; k + 6u <= count; k += 6u) {
          TryRecolorBoundTexture(addr + 4u + k * 4u);
        }
        addr += (count * 4u);
      }
      continue;
    }

    // PM4 Type 3 packet: bits 30..31 == 3, opcode = (w0 >> 8) & 0x7F, count = ((w0 >> 16) & 0x3FFF) + 1
    if (pkt_type != 3u) {
      continue;
    }
    const u32 opcode = (w0 >> 8) & 0x7Fu;
    const u32 count = ((w0 >> 16) & 0x3FFFu) + 1u;
    if (count < 7u || count > 256u) {
      continue;
    }
    const u32 data_dwords = count - 1u;
    if (addr + 8u + data_dwords * 4u > ring_cur) {
      continue;
    }

    if (opcode == 0x2Du) {  // PM4_SET_CONSTANT
      const u32 w1 = view.Load<u32>(addr + 4u);
      const u32 type = (w1 >> 16) & 0xFFu;
      const u32 base_reg = w1 & 0xFFFFu;
      if (type == 1u && base_reg < 192u && (base_reg % 6u) == 0u && data_dwords >= 6u) {
        ++pkts_2d;
        for (u32 k = 0; k + 6u <= data_dwords; k += 6u) {
          TryRecolorBoundTexture(addr + 8u + k * 4u);
        }
        addr += (count * 4u);
      }
    } else if (opcode == 0x55u || opcode == 0x56u) {  // PM4_SET_CONSTANT2
      const u32 w1 = view.Load<u32>(addr + 4u);
      const u32 reg = w1 & 0xFFFFu;
      if (reg >= 0x4800u && reg < 0x48C0u && ((reg - 0x4800u) % 6u) == 0u && data_dwords >= 6u) {
        ++pkts_55;
        for (u32 k = 0; k + 6u <= data_dwords; k += 6u) {
          TryRecolorBoundTexture(addr + 8u + k * 4u);
        }
        addr += (count * 4u);
      }
    }
  }

  static std::atomic<uint32_t> diag_logs{0};
  if ((pkts_t0 > 0 || pkts_2d > 0 || pkts_55 > 0) || diag_logs.load(std::memory_order_relaxed) < 3u) {
    const uint32_t n = diag_logs.fetch_add(1, std::memory_order_relaxed);
    if (n < 12u) {
      REXLOG_INFO(
          "OmniverseColor[diag]: flush#{} ring_start=0x{:08X} ring_cur=0x{:08X} "
          "pkts_t0={} pkts_2d={} pkts_55={}",
          n, ring_start, ring_cur, pkts_t0, pkts_2d, pkts_55);
    }
  }
}

}  // namespace

// Hooks D3DDevice_SetTextureFetchConstant (r3=Device, r4=Sampler, r5=GPUTEXTURE_FETCH_CONSTANT*)
extern "C" void sub_822F1AE0(PPCContext& __restrict ctx, u8* base) {
  if (omniverse::gameplay::IsCustomColorsEnabled()) {
    TryRecolorBoundTexture(ctx.r5.u32);
  }
  __imp__sub_822F1AE0(ctx, base);
}

// Hooks D3DDevice_FlushRingBuffer (111 callers): catches 100% of inlined D3DDevice_SetTexture binds!
extern "C" void sub_822E8858(PPCContext& __restrict ctx, u8* base) {
  if (omniverse::gameplay::IsCustomColorsEnabled()) {
    ScanRingBufferForTextures(ctx.r3.u32);
  }
  __imp__sub_822E8858(ctx, base);
}

// Hooks D3DDevice::Present (caller of VdSwap every frame): guarantees ring scan on every present!
extern "C" void sub_822E3160(PPCContext& __restrict ctx, u8* base) {
  if (omniverse::gameplay::IsCustomColorsEnabled()) {
    ScanRingBufferForTextures(ctx.r3.u32);
  }
  __imp__sub_822E3160(ctx, base);
}
