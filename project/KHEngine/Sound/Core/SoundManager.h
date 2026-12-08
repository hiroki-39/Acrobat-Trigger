#pragma once
#include <xaudio2.h>
#include <wrl.h>
#include <unordered_map>
#include <string>
#include <vector>
#include <fstream>
#include <cassert>

#pragma comment(lib,"xaudio2.lib")

namespace KHEngine {


class SoundManager
{
public:

	//チャンクヘッダ
	struct ChunkHeader
	{
		//チャンク前のID
		char id[4];

		//チャンクサイズ
		int32_t size;
	};

	//Riffヘッダーチャンク
	struct RiffHeader
	{
		//RIFF
		ChunkHeader chunk;
		//WAVE
		char type[4];
	};

	//FMTチャンク
	struct FormatChunk
	{
		//fmt
		ChunkHeader chunk;
		//波形フォーマット
		WAVEFORMATEX fmt;
	};

	//音声データ
	struct SoundData
	{
		//波形フォーマット
		WAVEFORMATEX wfex;

		// バッファ
		std::vector<BYTE> buffer;
	};

public:
	// サウンドマネージャーの取得
	static SoundManager* GetInstance();

	///<summary>
	/// 初期化
	///</summary>
	void Initialize();

	///<summary>
	/// 終了処理
	///</summary>
	void Finalize();

	///<summary>
	/// 音声データ読み込み（WAV 用・未使用）
	///</summary>
	SoundData SoundLoadWave(const char* filename);

	/// <summary>
	/// 音声ファイル読み込み（MP3 等を PCM に変換して返す）
	/// </summary>
	/// <param name="filename">音声ファイル名</param>
	SoundData SoundLoadFile(const std::string& filename);

	/// <summary>
	/// 音声データ解放
	/// </summary>
	void SoundUnload(SoundData* soundData);

	/// <summary>
	/// 音声ファイルを取得（キャッシュがあればそれを返し、なければロードしてキャッシュ）
	/// </summary>
	const SoundData& GetOrLoadSound(const std::string& filename);

	/// <summary>
	/// BGM再生（既存BGMがあれば停止して新BGMを開始）
	/// </summary>
	void PlayBGM(const std::string& filename, float volume = 0.125f, bool loop = true);

	/// <summary>
	/// BGM停止
	/// </summary>
	/// <param name="clearPending">保留中のBGMリクエストも消去するかどうか</param>
	void StopBGM(bool clearPending = true);

	/// <summary>
	/// ゲーム再生状態変更通知（Develop構成時用）
	/// </summary>
	void OnGamePlayStateChanged(bool isPlaying);

	/// <summary>
	/// BGM音量設定（0.0f〜1.0f）
	/// </summary>
	void SetBGMVolume(float volume);

	/// <summary>
	/// 現在のBGM音量取得
	/// </summary>
	float GetBGMVolume() const { return bgmVolume_; }

	/// <summary>
	/// BGM再生中かどうか
	/// </summary>
	bool IsBGMPlaying() const;

	/// <summary>
	/// 効果音（SE）のワンショット再生
	/// </summary>
	void PlaySE(const std::string& filename, float volume = 1.0f);

	/// <summary>
	/// 全効果音の停止
	/// </summary>
	void StopAllSE();

	/// <summary>
	/// 再生終了したSEボイスの回収・更新処理
	/// </summary>
	void Update();

	/// <summary>
	/// マスターミュート設定（BGM・SEすべて消音）
	/// </summary>
	void SetMasterMute(bool mute);

	/// <summary>
	/// MasterMutedかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsMasterMuted() const { return isMasterMuted_; }

	/// <summary>
	/// Masterミュートの有効／無効を切り替える。
	/// </summary>
	/// <param name="isMasterMuted_">isMasterMuted</param>
	void ToggleMasterMute() { SetMasterMute(!isMasterMuted_); }

	/// <summary>
	/// BGMミュート設定
	/// </summary>
	void SetBGMMute(bool mute);

	/// <summary>
	/// BGMMutedかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsBGMMuted() const { return isBgmMuted_; }

	/// <summary>
	/// BGMミュートの有効／無効を切り替える。
	/// </summary>
	/// <param name="isBgmMuted_">isBGMMuted</param>
	void ToggleBGMMute() { SetBGMMute(!isBgmMuted_); }

	/// <summary>
	/// SEミュート設定
	/// </summary>
	void SetSEMute(bool mute);

	/// <summary>
	/// SEMutedかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsSEMuted() const { return isSeMuted_; }

	/// <summary>
	/// SEミュートの有効／無効を切り替える。
	/// </summary>
	/// <param name="isSeMuted_">isSEMuted</param>
	void ToggleSEMute() { SetSEMute(!isSeMuted_); }

	/// <summary>
	/// マスター音量設定（0.0f〜1.0f）
	/// </summary>
	void SetMasterVolume(float volume);

	/// <summary>
	/// Master音量を取得する。
	/// </summary>
	/// <returns>取得したMaster音量。</returns>
	float GetMasterVolume() const { return masterVolume_; }

	/// <summary>
	/// SE音量設定（0.0f〜1.0f）
	/// </summary>
	void SetSEVolume(float volume);

	/// <summary>
	/// SE音量を取得する。
	/// </summary>
	/// <returns>取得したSE音量。</returns>
	float GetSEVolume() const { return seVolume_; }

	/// <summary>
	/// ImGuiによるオーディオコントロールUI描画
	/// </summary>
	void DrawImGuiAudioControls();

	///<summary>
	/// XAudio2の取得
	/// </summary>
	IXAudio2* GetXAudio2() const;

private:

	// 外部からインスタンス生成させない
	SoundManager() = default;

	/// <summary>
	/// SoundManagerのデストラクタ。
	/// </summary>
	~SoundManager() { Finalize(); }

	/// <summary>
	/// SoundManagerのコンストラクタ。
	/// </summary>
	SoundManager(const SoundManager&) = delete;
	SoundManager& operator=(const SoundManager&) = delete;

private:

	Microsoft::WRL::ComPtr<IXAudio2> xAudio2_;
	IXAudio2MasteringVoice* masteringVoice_ = nullptr;

	// サウンドデータキャッシュ
	std::unordered_map<std::string, SoundData> soundCache_;

	// BGM用ボイスと再生中ファイル名
	IXAudio2SourceVoice* bgmVoice_ = nullptr;
	std::string currentBgmName_;
	float bgmVolume_ = 0.125f;

	// 保留中BGM情報と一時停止状態
	struct PendingBGM
	{
		std::string filename;
		float volume = 0.125f;
		bool loop = true;
		bool hasPending = false;
	};
	PendingBGM pendingBgm_;
	bool isBgmPaused_ = false;

	// 再生中SEボイスのリスト
	std::vector<IXAudio2SourceVoice*> activeSEVoices_;

	// ミュート状態と音量設定
	bool isMasterMuted_ = false;
	bool isBgmMuted_ = false;
	bool isSeMuted_ = false;
	float masterVolume_ = 1.0f;
	float seVolume_ = 1.0f;
};

} // namespace KHEngine
