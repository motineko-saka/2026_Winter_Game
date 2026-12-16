#pragma once
#include <string>
#include <vector>

// つけられない 名前（Data/CSVData/NgName.csv）を しらべる
//
//   ことば,しらべかた
//     ふくむ … 名前の どこかに 入っていたら だめ
//     おなじ … 名前が ぴったり おなじ ときだけ だめ
//     ゆるす … だめな ことばを ふくんでいても、この ことばの 中なら よい（例：パチンコ）
//
//   ひらがな／カタカナ、大文字／小文字、ちいさい「ゃゅょ」は おなじ ものとして くらべる。
//   記号・数字・「ー」「っ」を はさんだり、おなじ 文字を かさねたり しても 見つける
class NameFilter
{
public:

	static NameFilter& GetInstance(void);

	// CSV を 読む（はじめて しらべる ときに 自動で よばれる）。ファイルが なければ 何も 止めない
	void Load(void);

	// つけてよい 名前なら true
	bool IsAllowed(const std::string& name);

	// だめな ときに ひっかかった ことば（なければ 空）
	std::string FindNgWord(const std::string& name);

private:

	using Text = std::vector<std::string>;	// 1文字ずつに わけた 文字列

	struct Word
	{
		std::string source;		// CSV に 書いた とおりの ことば
		Text text;				// くらべる ための 形
	};

	static Text Split(const std::string& s);
	static Text Fold(const std::string& s);			// かな・大文字小文字を そろえて 記号を とる
	static std::vector<Text> MakeForms(const Text& base);	// ごまかしを とった 形を ならべる
	static size_t Find(const Text& text, const Text& word, size_t from);

	bool loaded_ = false;
	std::vector<Word> contains_;
	std::vector<Word> equals_;
	std::vector<Word> allows_;
};
