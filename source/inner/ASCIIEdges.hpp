/// Langulus::Module::ASCII
/// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Langulus/Math/Color.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <optional>
#include <string_view>

namespace Langulus::ASCII {
   inline Math::RGBAf EdgeForeground(Math::RGBAf const& surface, Real distance) {
      constexpr Real halfContrastDistance = 40;
      const auto opacity = 0.12_real
         + 0.88_real * halfContrastDistance / (halfContrastDistance + distance);
      const auto luminance = 0.299f * surface.r + 0.587f * surface.g + 0.114f * surface.b;
      const float ink = luminance >= 0.5f ? 0.0f : 1.0f;
      const auto tint = [=](float channel) {
         return std::lerp(std::clamp(channel, 0.0f, 1.0f), ink, static_cast<float>(opacity));
      };
      return {tint(surface.r), tint(surface.g), tint(surface.b), 1.0f};
   }

   inline std::string_view SlopedEdgeGlyph(
      bool vertical, int outward, float split, auto const& depthAt
   ) {
      const auto sample = [&](int along, int across) {
         return vertical ? depthAt(outward * across, along) : depthAt(along, outward * across);
      };
      const auto advance = [&](int along, int across) -> std::optional<int> {
         const auto inside = sample(along, across);
         const auto outside = sample(along, across + 1);
         if (not inside or not outside)
            return {};
         if (*inside <= split) {
            if (*outside > split)
               return across;
            const auto next = sample(along, across + 2);
            if (next and *next > split)
               return across + 1;
         }
         else if (*outside > split) {
            const auto next = sample(along, across - 1);
            if (next and *next <= split)
               return across - 1;
         }
         return {};
      };

      // Follow the last foreground cell in each lane, then fit its staircase.
      // Looking beyond 3x3 makes gentle slopes distinguishable from flat lines.
      constexpr int radius = 4;
      std::array<int, radius> left {}, right {};
      int leftHeight = 0, rightHeight = 0;
      int sum = 0, moment = 0, squared = 0, span = 0;
      bool rises = false, falls = false;
      for (int i = 1; i <= radius; ++i) {
         const auto a = advance(-i, leftHeight);
         const auto b = advance( i, rightHeight);
         if (not a or not b)
            break;
         rises |= *a < leftHeight or *b > rightHeight;
         falls |= *a > leftHeight or *b < rightHeight;
         if (rises and falls)
            return {};
         left[i - 1] = leftHeight = *a;
         right[i - 1] = rightHeight = *b;
         sum += *a + *b;
         moment += i * (*b - *a);
         squared += 2 * i * i;
         span = i;
      }
      if (span < 2 or moment == 0)
         return {};

      const float slope = static_cast<float>(moment) / squared;
      const float phase = static_cast<float>(sum) / (2 * span + 1);
      for (int i = 1; i <= span; ++i) {
         if (std::abs(left[i - 1] - (phase - i * slope)) > 0.65f
         or std::abs(right[i - 1] - (phase + i * slope)) > 0.65f)
            return {};
      }

      const auto steepness = std::abs(slope);
      const auto offset = outward * phase;
      if (vertical and steepness < 0.67f)
         return offset < -0.17f ? "⎸" : offset > 0.17f ? "⎹" : "|";
      if (not vertical and steepness < 0.45f) {
         constexpr std::string_view scanlines[] {"‾", "⎺", "⎻", "-", "⎼", "⎽", "_"};
         return scanlines[std::clamp(static_cast<int>(std::round(offset * 6)) + 3, 0, 6)];
      }

      const bool rising = outward * slope < 0;
      if (not vertical and steepness < 0.8f)
         return rising ? "⟋" : "⟍";
      return rising ? "╱" : "╲";
   }

   // Samples are in row-major order, with the glyph drawn at index 4.
   inline std::string_view EdgeGlyph(
      std::array<float, 9> const& depth, float clearDepth, auto const& colorAt,
      auto const& depthAt
   ) {
      const auto center = depth[4];
      if (center == clearDepth)
         return " ";

      // Perspective depth is compressed near the far plane. Keep a floor
      // above interpolation noise without losing distant edges.
      const auto headroom = clearDepth - center;
      const auto tolerance = std::max(8 * std::numeric_limits<float>::epsilon(),
         0.005f * headroom);
      const auto lowContrast = [&](int index) {
         constexpr float threshold = 0.10f;
         const auto& a = colorAt(4);
         const auto& b = colorAt(index);
         const float r = a.r - b.r, g = a.g - b.g, bDiff = a.b - b.b;
         return r*r + g*g + bDiff*bDiff < threshold*threshold;
      };

      struct Corner {
         int acrossA, acrossB, alongA, alongB, flankA, flankB, inside;
         std::string_view glyph;
      };
      constexpr Corner corners[] {
         {1, 3, 5, 7, 2, 6, 8, "┌"},
         {1, 5, 3, 7, 0, 8, 6, "┐"},
         {7, 3, 5, 1, 0, 8, 2, "└"},
         {7, 5, 3, 1, 2, 6, 0, "┘"}
      };
      for (const auto& c : corners) {
         // The two flanks distinguish a turn from a diagonal silhouette.
         const auto farthestInside = std::max({center, depth[c.alongA], depth[c.alongB], depth[c.inside]});
         const auto nearestOutside = std::min({depth[c.acrossA], depth[c.acrossB], depth[c.flankA], depth[c.flankB]});
         const auto gap = nearestOutside - farthestInside;
         if (gap <= tolerance)
            continue;
         const auto nearestInside = std::min({center, depth[c.alongA], depth[c.alongB], depth[c.inside]});
         if ((nearestOutside == clearDepth or gap > farthestInside - nearestInside)
         and lowContrast(c.acrossA) and lowContrast(c.acrossB))
            return c.glyph;
      }

      // The stroke can lie on a tilted surface; require the gap between
      // surfaces to exceed the depth variation within the stroke.
      const auto farthest = *std::max_element(depth.begin(), depth.end());
      const auto split = center + (farthest - center) * 0.5f;
      unsigned farther = 0;
      if (farthest - center > tolerance) {
         auto nearestInside = center;
         auto farthestInside = center;
         auto nearestOutside = farthest;
         for (int i = 0; i < 9; ++i) {
            if (depth[i] > split) {
               farther |= 1u << i;
               nearestOutside = std::min(nearestOutside, depth[i]);
            }
            else {
               nearestInside = std::min(nearestInside, depth[i]);
               farthestInside = std::max(farthestInside, depth[i]);
            }
         }
         if (nearestOutside - farthestInside <= tolerance + (farthestInside - nearestInside))
            farther = 0;
      }

      if (farther) {
         constexpr unsigned diagonals = (1u << 0) | (1u << 2) | (1u << 6) | (1u << 8);
         constexpr unsigned cardinals = (1u << 1) | (1u << 3) | (1u << 5) | (1u << 7);
         std::string_view glyph;
         if ((farther & diagonals) == diagonals) {
            // Thin strokes use one bit per arm, ordered north, west, east, south.
            unsigned arms = 0;
            for (const int i : {1, 3, 5, 7})
               arms = (arms << 1) | ((farther & (1u << i)) == 0);
            constexpr std::string_view strokes[] {
               " ", "╷", "╶", "┌", "╴", "┐", "─", "┬",
               "╵", "│", "└", "├", "┘", "┤", "┴", "┼"
            };
            glyph = strokes[arms];
         }
         else if (farther == cardinals) {
            const auto diagonalGap = (depth[0] - depth[2]) + (depth[8] - depth[6]);
            glyph = std::abs(diagonalGap) > 2 * tolerance ? "⤫" : "╳";
         }
         else {
            // A single recessed diagonal is an inside rather than outside corner.
            constexpr std::array<std::string_view, 9> insideCorners {
               "╯", {}, "╰", {}, {}, {}, "╮", {}, "╭"
            };
            for (const int i : {0, 2, 6, 8}) {
               if (farther != (1u << i))
                  continue;

               const int dx = i % 3 - 1, dy = i / 3 - 1;
               const auto alongX = depthAt(2 * dx, 0), alongY = depthAt(0, 2 * dy);
               const auto outsideX = depthAt(2 * dx, dy), outsideY = depthAt(dx, 2 * dy);
               // Only a turn keeps both arms in front while the recess continues
               // behind both. A diagonal step would trace a second line here.
               if (not alongX or not alongY or not outsideX or not outsideY
               or *alongX > split or *alongY > split or *outsideX <= split or *outsideY <= split)
                  return " ";
               glyph = insideCorners[i];
               break;
            }
         }
         if (not glyph.empty()) {
            for (int i = 0; i < 9; ++i) {
               if ((farther & (1u << i)) and not lowContrast(i))
                  return " ";
            }
            return glyph;
         }
      }

      const auto bend = [&](float middle, float a, float b) {
         const auto before = a - middle;
         const auto after = b - middle;
         const auto change = before + after;
         // A plane has constant screen-space depth slope. At a depth step,
         // draw on the near side, but also keep valleys (both sides nearer).
         if (change < 0 and (before >= -tolerance or after >= -tolerance))
            return 0.0f;
         return std::abs(change);
      };

      struct Direction {
         int a, b;
         float weight, strength;
         std::string_view glyph;
      };
      const Direction directions[] {
         {3, 5, 1.0f, bend(center, depth[3], depth[5]), "│"},
         {1, 7, 1.0f, bend(center, depth[1], depth[7]), "─"},
         {2, 6, 0.5f, bend(center, depth[2], depth[6]), "╲"},
         {0, 8, 0.5f, bend(center, depth[0], depth[8]), "╱"}
      };
      const Direction* best = nullptr;
      auto score = tolerance;
      for (int i = 0; i < 4; ++i) {
         // Prefer a sharp bend across the stroke and a steady slope along it.
         const auto& edge = directions[i];
         const auto& along = directions[i ^ 1];
         const auto candidate = edge.strength * edge.weight - along.strength * along.weight;
         if (candidate > score) {
            score = candidate;
            best = &edge;
         }
      }
      if (best and (not lowContrast(best->a) or not lowContrast(best->b)))
         return " ";

      const bool preferVertical = best and best->a == 3;
      for (const bool vertical : {preferVertical, not preferVertical}) {
         const int before = vertical ? 3 : 1;
         const int after = vertical ? 5 : 7;
         const bool farBefore = (farther & (1u << before)) != 0;
         const bool farAfter = (farther & (1u << after)) != 0;
         if (farBefore != farAfter and lowContrast(before) and lowContrast(after)) {
            const auto glyph = SlopedEdgeGlyph(vertical, farBefore ? -1 : 1, split, depthAt);
            if (not glyph.empty())
               return glyph;
         }
      }
      if (not best)
         return " ";

      // Suppress weaker parallel responses across the stroke. Break ties
      // toward the nearer cell, then by scan order for equal depths.
      for (const int i : {best->a, best->b}) {
         if (depth[i] == clearDepth)
            continue;
         const auto outer = depthAt(2 * (i % 3 - 1), 2 * (i / 3 - 1));
         if (not outer)
            continue;
         const auto nearby = bend(depth[i], center, *outer);
         const auto difference = (nearby - best->strength) * best->weight;
         if (difference > tolerance or (std::abs(difference) <= tolerance
         and (depth[i] < center or (depth[i] == center and i == best->a))))
            return " ";
      }
      return best->glyph;
   }
}
