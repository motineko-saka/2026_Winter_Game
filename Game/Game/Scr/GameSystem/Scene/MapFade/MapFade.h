#pragma once

// マップを 移動する ときの 専用フェード（画面を おおう → マップを きりかえる → ひらく）
//   DOOR … 建物の 出入り：主人公に むかって まるく とじて、行き先で まるく ひらく
//   ROAD … 道路・町 の あいだ：深紅の カーテン（金の レースつき）が 進む 向きに あわせて とおりすぎる
//   CAVE … どうくつ・いせき・やしき：ランプの あかりが ちぢむように くらく なる
//   FLY  … そらをとぶ：白い くもが もくもく わいて 晴れる
//   SHORT … おなじ マップの 中の ワープ：みじかい 暗転
// 動かし方（時間の 管理）は GameScene::UpdateWarp。ここは 種類を きめて 描くだけ
class MapFade
{
public:

	enum class Kind
	{
		SHORT,
		DOOR,
		ROAD,
		CAVE,
		FLY,
	};

	// 出発と 到着の ステージから 種類を きめる（戦闘背景と 地名の あるなしで 見わける）
	static Kind KindOf(int fromStage, int toStage);

	// 暗い ところ（どうくつ・遺跡・やしき・アジト）か ／ 建物の 中か
	static bool IsDark(int stageId);
	static bool IsIndoor(int stageId);

	// かかる フレーム数（opening=false：おおう／true：ひらく）。はやさは ここの 中の 表で かえられる
	static int Frames(Kind kind, bool opening);

	// 描く。t は すすみぐあい（0〜1）、x・y は 主人公の 画面上の 位置、dx・dy は 進む 向き
	static void Draw(Kind kind, bool opening, float t, int x, int y, int dx, int dy);
};
