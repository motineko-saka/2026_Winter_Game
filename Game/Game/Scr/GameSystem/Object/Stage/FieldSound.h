#pragma once

#include <string>
#include <unordered_map>
#include "../../Scene/MapFade/MapFade.h"

// フィールドの 効果音（あるく 音・マップ移動の 音）。音は Tools/make_field_se.py で 作る
//   あるく 音 … Data/Sound/SE/Step/<地面>_1〜6.wav。どの チップが どの 地面かは Data/Map/Mapcsv/FootStep.csv
//   ほか       … Data/Sound/SE/Field/<名前>.wav
class FieldSound
{
public:

	// Data/Sound/SE/Field/<名前>.wav を 鳴らす
	static void Play(const std::string& name);

	// 頭の 上の ふきだし（@emote）の 音
	static void PlayEmote(const std::string& mark);

	// マップ移動の 音：出発（画面を おおう とき）と 到着（マップが きりかわった とき）
	//   groundChip … ワープする マスの 地面の チップ（流砂か どうかを 見わける）
	static std::string DepartSe(int fromStage, int toStage, MapFade::Kind kind, const std::string& ground);
	static std::string ArriveSe(int toStage, MapFade::Kind kind);

	// ---- あるく 音 ----
	void Load(const std::string& filename);

	// マスの 地面の 名前（FootStep.csv。物 → 床 の じゅんに さがす。書いて いなければ dirt）
	std::string GroundAt(float worldX, float worldY) const;

	// 毎フレーム よぶ。すすんだ 長さに あわせて 足音を 鳴らす
	//   sliding … すべる床・矢印の床で 流されている　jumping … 段差を とんでいる
	void UpdateStep(float x, float y, bool running, bool sliding, bool jumping, bool surfing);

	// ワープしたとき：つぎの 足音を 数えなおす
	void Reset(float x, float y);

private:

	std::unordered_map<int, std::string> groundKind_;	// 床の チップ → 地面
	std::unordered_map<int, std::string> objectKind_;	// 物の チップ → 地面
	int volume_ = 45;			// あるく 音の 音量（%）
	float walkDistance_ = 128.0f;	// 1歩の 長さ（ピクセル）
	float runDistance_ = 200.0f;

	float lastX_ = 0.0f;
	float lastY_ = 0.0f;
	float rest_ = 0.0f;			// つぎの 足音までの のこり
	int variant_ = 0;			// さいごに 鳴らした しゅるい（つづけて おなじ ものは えらばない）
	bool moving_ = false;
	bool sliding_ = false;
	bool jumping_ = false;
};
