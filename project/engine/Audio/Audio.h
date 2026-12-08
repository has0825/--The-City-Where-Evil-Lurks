#pragma once
#include <Windows.h>
#include <wrl.h>
#include <string>
#include <vector>
#include <xaudio2.h>

namespace myEngine {

/// <summary>
/// 読み込み済みの音声データ（波形フォーマットとPCMバッファ）を保持する構造体。
/// 読み込みと再生を分離するために使用する。
/// </summary>
struct SoundData {
	WAVEFORMATEX wfex;
	std::vector<BYTE> pBuffer;
	unsigned int bufferSize;
};

/// <summary>
/// XAudio2 を用いて音声ファイルの読み込み・再生・ミュート制御を行うクラス。
/// </summary>
class Audio {
public:
	/// <summary>
	/// XAudio2 とマスターボイスを初期化・解放します。
	/// </summary>
	void Initialize();
	void Finalize();

	/// <summary>
	/// 音声ファイル（.wav / .mp3 / .aac 等）を読み込みます。
	/// </summary>
	/// <param name="filename">読み込む音声ファイルのパス</param>
	/// <returns>読み込んだ音声データ</returns>
	SoundData LoadAudio(const std::string& filename);

	/// <summary>
	/// 読み込み済みの音声データを再生します。
	/// </summary>
	/// <param name="soundData">LoadAudio で読み込んだデータ</param>
	/// <param name="loop">ループ再生するかどうか</param>
	/// <param name="volume">音量 (0.0f ～ 1.0f)</param>
	void PlayWave(const SoundData& soundData, bool loop = false, float volume = 1.0f);

	/// <summary>
	/// ミュート状態を設定・取得します。
	/// </summary>
	void SetMuted(bool isMuted) { isMuted_ = isMuted; }
	bool IsMuted() const { return isMuted_; }

private:
	Microsoft::WRL::ComPtr<IXAudio2> xAudio2_;
	IXAudio2MasteringVoice* masterVoice_ = nullptr;
	bool isMuted_ = true; // デフォルトでミュート(消音)状態
};

} // namespace myEngine
