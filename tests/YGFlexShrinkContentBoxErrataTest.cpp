/*
 * Copyright (c) Meta Platforms, Inc. and affiliates.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include <vector>

#include <gtest/gtest.h>
#include <yoga/Yoga.h>

namespace {

struct ShrinkItem {
  float flexShrink;
  float width;
  float minWidth = YGUndefined;
  float paddingRight = 0;
};

std::vector<float> shrinkRow(
    bool rowUsesBorderBox,
    float width,
    const std::vector<ShrinkItem>& items) {
  const YGConfigRef itemConfig = YGConfigNew();
  const YGConfigRef rowConfig = YGConfigNew();
  if (!rowUsesBorderBox) {
    YGConfigSetErrata(
        rowConfig,
        static_cast<YGErrata>(
            YGConfigGetErrata(rowConfig) & ~YGErrataFlexShrinkUsesBorderBox));
  }
  const YGNodeRef row = YGNodeNewWithConfig(rowConfig);
  YGNodeStyleSetFlexDirection(row, YGFlexDirectionRow);
  YGNodeStyleSetWidth(row, width);
  for (size_t i = 0; i < items.size(); i++) {
    const YGNodeRef item = YGNodeNewWithConfig(itemConfig);
    YGNodeStyleSetFlexShrink(item, items[i].flexShrink);
    YGNodeStyleSetWidth(item, items[i].width);
    YGNodeStyleSetMinWidth(item, items[i].minWidth);
    YGNodeStyleSetPadding(item, YGEdgeRight, items[i].paddingRight);
    YGNodeInsertChild(row, item, i);
  }
  YGNodeCalculateLayout(row, YGUndefined, YGUndefined, YGDirectionLTR);
  std::vector<float> widths;
  for (size_t i = 0; i < items.size(); i++) {
    widths.push_back(YGNodeLayoutGetWidth(YGNodeGetChild(row, i)));
  }
  YGNodeFreeRecursive(row);
  YGConfigFree(rowConfig);
  YGConfigFree(itemConfig);
  return widths;
}

} // namespace

TEST(YogaTest, flex_shrink_uses_border_box_by_default) {
  const std::vector<ShrinkItem> items = {
      {.flexShrink = 1, .width = 100},
      {.flexShrink = 1, .width = 130, .paddingRight = 30}};
  EXPECT_EQ((std::vector<float>{87, 113}), shrinkRow(true, 200, items));
  EXPECT_EQ((std::vector<float>{85, 115}), shrinkRow(false, 200, items));
}

TEST(YogaTest, all_frozen_fractional_flex_shrink_keeps_sizes_by_default) {
  const std::vector<ShrinkItem> items = {
      {.flexShrink = 0.5f, .width = 100, .minWidth = 40},
      {.flexShrink = 0.5f, .width = 100, .minWidth = 40}};
  EXPECT_EQ((std::vector<float>{50, 50}), shrinkRow(true, 50, items));
  EXPECT_EQ((std::vector<float>{40, 40}), shrinkRow(false, 50, items));
}

TEST(YogaTest, flex_shrink_with_padding_grown_past_flex_basis_on_relayout) {
  const YGConfigRef config = YGConfigNew();
  YGConfigSetErrata(config, YGErrataNone);

  const YGNodeRef root = YGNodeNewWithConfig(config);
  YGNodeStyleSetWidth(root, 100);
  YGNodeStyleSetHeight(root, 100);

  const YGNodeRef child0 = YGNodeNewWithConfig(config);
  YGNodeStyleSetFlexShrink(child0, 4);
  YGNodeStyleSetFlexBasis(child0, 20);
  YGNodeStyleSetPaddingPercent(child0, YGEdgeBottom, 10);
  YGNodeInsertChild(root, child0, 0);

  const YGNodeRef child1 = YGNodeNewWithConfig(config);
  YGNodeStyleSetFlexShrink(child1, 1);
  YGNodeStyleSetFlexBasis(child1, 100);
  YGNodeInsertChild(root, child1, 1);

  YGNodeCalculateLayout(root, YGUndefined, YGUndefined, YGDirectionLTR);
  EXPECT_EQ(14, YGNodeLayoutGetHeight(child0));
  EXPECT_EQ(86, YGNodeLayoutGetHeight(child1));

  YGNodeStyleSetWidth(root, 400);
  YGNodeCalculateLayout(root, YGUndefined, YGUndefined, YGDirectionLTR);
  EXPECT_EQ(40, YGNodeLayoutGetHeight(child0));
  EXPECT_EQ(60, YGNodeLayoutGetHeight(child1));

  YGNodeFreeRecursive(root);
  YGConfigFree(config);
}
