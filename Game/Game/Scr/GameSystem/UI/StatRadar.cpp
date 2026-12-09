#include "StatRadar.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <DxLib.h>
#include "UiSkin.h"

namespace
{
	// グラフの 頂点の 順（上から 時計まわり）→ StatIndex
	const int ORDER[STAT_COUNT] = { STAT_HP, STAT_ATK, STAT_DEF, STAT_SPD, STAT_SPDEF, STAT_SPATK };

	const char* const SHORT_NAMES[STAT_COUNT] = { "HP", "攻", "防", "特攻", "特防", "速" };		// StatIndex の 順
	const char* const FULL_NAMES[STAT_COUNT] = { "HP", "こうげき", "ぼうぎょ", "とくこう", "とくぼう", "すばやさ" };

	const double PI = 3.14159265358979;

	// 頂点 k（0〜5）の 向き。上（-90度）から 60度ずつ
	void Dir(int k, double& dx, double& dy)
	{
		const double a = (-90.0 + 60.0 * k) * PI / 180.0;
		dx = std::cos(a);
		dy = std::sin(a);
	}
}

void StatRadar::Draw(int cx, int cy, int radius, const std::array<int, STAT_COUNT>& values, int maxValue,
	unsigned int fillColor, Labels labels)
{
	if (radius <= 0 || maxValue <= 0)
	{
		return;
	}
	const unsigned int gridColor = 0xC9A04A;	// 外わく：金
	const unsigned int axisColor = 0x5E4A30;	// 目もり：くすんだ 金

	// 目もり（外わく と 1/3・2/3 の 6角形）
	for (int ring = 1; ring <= 3; ring++)
	{
		const double r = radius * ring / 3.0;
		for (int k = 0; k < STAT_COUNT; k++)
		{
			double dx1, dy1, dx2, dy2;
			Dir(k, dx1, dy1);
			Dir((k + 1) % STAT_COUNT, dx2, dy2);
			DrawLine(cx + static_cast<int>(dx1 * r), cy + static_cast<int>(dy1 * r),
				cx + static_cast<int>(dx2 * r), cy + static_cast<int>(dy2 * r), ring == 3 ? gridColor : axisColor);
		}
	}
	// 中心から 各頂点への 線
	for (int k = 0; k < STAT_COUNT; k++)
	{
		double dx, dy;
		Dir(k, dx, dy);
		DrawLine(cx, cy, cx + static_cast<int>(dx * radius), cy + static_cast<int>(dy * radius), axisColor);
	}

	// 値の 6角形（中心からの 三角形を 6まい ぬって、ふちを 描く）
	int px[STAT_COUNT];
	int py[STAT_COUNT];
	for (int k = 0; k < STAT_COUNT; k++)
	{
		const int v = std::max(0, std::min(values[ORDER[k]], maxValue));
		const double r = static_cast<double>(radius) * v / maxValue;
		double dx, dy;
		Dir(k, dx, dy);
		px[k] = cx + static_cast<int>(dx * r);
		py[k] = cy + static_cast<int>(dy * r);
	}
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 140);
	for (int k = 0; k < STAT_COUNT; k++)
	{
		const int n = (k + 1) % STAT_COUNT;
		DrawTriangle(cx, cy, px[k], py[k], px[n], py[n], fillColor, TRUE);
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	for (int k = 0; k < STAT_COUNT; k++)
	{
		const int n = (k + 1) % STAT_COUNT;
		DrawLine(px[k], py[k], px[n], py[n], fillColor);
		DrawLine(px[k], py[k] + 1, px[n], py[n] + 1, fillColor);	// すこし 太く
	}

	// ラベル（6角形の 外がわ。上下は まんなか、左右は 外に むけて そろえる）
	if (labels == Labels::NONE)
	{
		return;
	}
	// 小さい グラフ（SHORT）は 小さい 文字で
	const int font = (labels == Labels::SHORT) ? UiSkin::SmallFont() : -1;
	const int fontH = (font >= 0) ? GetFontSizeToHandle(font) : GetFontSize();
	const int gap = std::max(4, fontH / 3);
	for (int k = 0; k < STAT_COUNT; k++)
	{
		const int stat = ORDER[k];
		const std::string text = (labels == Labels::SHORT)
			? std::string(SHORT_NAMES[stat]) + std::to_string(values[stat])
			: std::string(FULL_NAMES[stat]) + " " + std::to_string(values[stat]);
		const int w = (font >= 0)
			? GetDrawStringWidthToHandle(text.c_str(), static_cast<int>(text.size()), font)
			: GetDrawStringWidth(text.c_str(), static_cast<int>(text.size()));

		double dx, dy;
		Dir(k, dx, dy);
		const int ax = cx + static_cast<int>(dx * (radius + gap));
		const int ay = cy + static_cast<int>(dy * (radius + gap));
		int x = ax - w / 2;
		int y = ay - fontH / 2;
		if (dx > 0.1)
		{
			x = ax;				// 右がわ：左を そろえる
		}
		else if (dx < -0.1)
		{
			x = ax - w;			// 左がわ：右を そろえる
		}
		if (k == 0)
		{
			y = ay - fontH;		// 上
		}
		else if (k == 3)
		{
			y = ay;				// 下
		}
		const bool full = (values[stat] >= maxValue);
		const unsigned int color = full ? UiSkin::GOLD : UiSkin::TEXT;	// 最大なら 金色
		if (font >= 0)
		{
			DrawStringToHandle(x, y, text.c_str(), color, font);
		}
		else
		{
			DrawString(x, y, text.c_str(), color);
		}
	}
}
