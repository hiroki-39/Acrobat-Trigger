#pragma once
#include "KHEngine/Graphics/3d/Object/Object3dCommon.h"
#include "KHEngine/Math/MathCommon.h"
#include "KHEngine/Math/CollisionMath.h"
#include "KHEngine/Graphics/3d/Model/Model.h"
#include "KHEngine/Graphics/3d/Model/ModelManager.h"
#include "KHEngine/Graphics/3d/Camera/Camera.h"

namespace KHEngine
{


	class Object3d
	{
	public:// 構造体

		/// <summary>
		/// シェーダーのライティング／演出モード番号（SetSelectLightings 用）
		/// </summary>
		struct LightingMode
		{
			static constexpr int32_t kNone = 0;  // フラット／ライティング無効
			static constexpr int32_t kBeamPlasma = 6;  // ビーム・プラズマ発光
			static constexpr int32_t kTerrainCyber = 7;  // 地形・環境用
			static constexpr int32_t kPlayerCyber = 8;  // 自機ホログラム装甲・ネオンリム
			static constexpr int32_t kBossCyber = 9;  // 装甲列車ボス用
			static constexpr int32_t kNeonEmissive = 10; // 純粋ネオン自己発光
			static constexpr int32_t kWeaponMissileCyber = 11; // ミサイル・メモリ武装発光
			static constexpr int32_t kHologramFrame = 12; // ボム・ファンネル外枠
			static constexpr int32_t kHologramCore = 13; // ボム・ファンネル内部コア
			static constexpr int32_t kEnemyCyber = 14; // 通常敵用
			static constexpr int32_t kRingItemCyber = 15; // リング・アイテム用
			static constexpr int32_t kWeaponTransformScan = 16; // 武装換装・解除スキャン
		};

		struct TransformationMatrix
		{
			Matrix4x4 WVP;
			Matrix4x4 World;
			Matrix4x4 WorldInverseTranspose;
		};


		struct DirectionlLight
		{
			Vector4 color; // ライトの色
			Vector3 direction; //ライトの向き
			float intensity; //輝度
		};

		// GPU用カメラ構造体
		struct CameraForGPU
		{
			Vector3 worldPosition;
			float padding;
		};

		struct PointLight
		{
			Vector4 color;		// ライトの色
			Vector3 direction;  //ライトの向き
			float intensity;	//輝度
			float radius;		// 光の届く範囲
			float decry;		// 減衰率
		};

		struct SpotLight
		{
			Vector4 color;		// ライトの色
			Vector3 position;	// ライトの位置
			float intensity;	// 輝度
			Vector3 direction;	// ライトの向き
			float distance;		// 光の届く範囲
			float decay;		// 減衰率
			float cosAngle;		// コサイン値(スポットライトの角度)
			float padding[2];	// パディング
		};

	public://メンバ関数

		/// <summary>
		/// 初期化
		/// </summary>
		void Initialize(Object3dCommon* object3dCommon);

		/// <summary>
		/// 更新処理
		/// </summary>
		void Update();

		/// <summary>
		/// 描画処理
		/// </summary>
		void Draw();

		// --- Getter ---
		const Vector3& GetScale() const { return transform_.scale; }

		/// <summary>
		/// 回転を取得する。
		/// </summary>
		/// <returns>取得した回転。</returns>
		const Vector3& GetRotation() const { return transform_.rotation; }

		/// <summary>
		/// 回転Quaternionを取得する。
		/// </summary>
		/// <returns>取得した回転Quaternion。</returns>
		const Quaternion& GetRotationQuaternion() const { return transform_.rotationQuat; }

		/// <summary>
		/// Translateを取得する。
		/// </summary>
		/// <returns>取得したTranslate。</returns>
		const Vector3& GetTranslate() const { return transform_.translate; }

		/// <summary>
		/// Getmatワールド処理を行う。
		/// </summary>
		/// <returns>処理結果の戻り値。</returns>
		const Matrix4x4& GetmatWorld() const { return worldMatrix_; }

		/// <summary>
		/// Directionalライト色を取得する。
		/// </summary>
		/// <returns>取得したDirectionalライト色。</returns>
		Vector4 GetDirectionalLightColor() const;

		/// <summary>
		/// Directionalライト方向を取得する。
		/// </summary>
		/// <returns>取得したDirectionalライト方向。</returns>
		Vector3 GetDirectionalLightDirection() const;

		/// <summary>
		/// DirectionalライトIntensityを取得する。
		/// </summary>
		/// <returns>取得したDirectionalライトIntensity。</returns>
		float GetDirectionalLightIntensity() const;

		// PointLight getters
		Vector4 GetPointLightColor() const;

		/// <summary>
		/// Pointライト位置を取得する。
		/// </summary>
		/// <returns>取得したPointライト位置。</returns>
		Vector3 GetPointLightPosition() const;

		/// <summary>
		/// PointライトIntensityを取得する。
		/// </summary>
		/// <returns>取得したPointライトIntensity。</returns>
		float GetPointLightIntensity() const;

		/// <summary>
		/// Pointライト半径を取得する。
		/// </summary>
		/// <returns>取得したPointライト半径。</returns>
		float GetPointLightRadius() const;

		/// <summary>
		/// PointライトDecryを取得する。
		/// </summary>
		/// <returns>取得したPointライトDecry。</returns>
		float GetPointLightDecry() const;

		// SpotLight getters
		Vector4 GetSpotLightColor() const;

		/// <summary>
		/// Spotライト位置を取得する。
		/// </summary>
		/// <returns>取得したSpotライト位置。</returns>
		Vector3 GetSpotLightPosition() const;

		/// <summary>
		/// Spotライト方向を取得する。
		/// </summary>
		/// <returns>取得したSpotライト方向。</returns>
		Vector3 GetSpotLightDirection() const;

		/// <summary>
		/// SpotライトIntensityを取得する。
		/// </summary>
		/// <returns>取得したSpotライトIntensity。</returns>
		float GetSpotLightIntensity() const;

		/// <summary>
		/// Spotライト距離計算を取得する。
		/// </summary>
		/// <returns>取得したSpotライト距離計算。</returns>
		float GetSpotLightDistance() const;

		/// <summary>
		/// SpotライトDecayを取得する。
		/// </summary>
		/// <returns>取得したSpotライトDecay。</returns>
		float GetSpotLightDecay() const;

		/// <summary>
		/// SpotライトAngleDegを取得する。
		/// </summary>
		/// <returns>取得したSpotライトAngleDeg。</returns>
		float GetSpotLightAngleDeg() const;

		// --- Setter ---
		void SetModel(Model* model) { this->model_ = model; }

		/// <summary>
		/// モデルを設定する。
		/// </summary>
		/// <param name="filePath">ファイルパス</param>
		void SetModel(const std::string& filePath);

		/// <summary>
		/// スケールを設定する。
		/// </summary>
		/// <param name="scale">スケール値</param>
		void SetScale(const Vector3& scale) { transform_.scale = scale; }

		/// <summary>
		/// 回転を設定する。
		/// </summary>
		/// <param name="rotation">回転角</param>
		void SetRotation(const Vector3& rotation) { transform_.rotation = rotation; transform_.useQuaternion = false; }

		/// <summary>
		/// 回転Quaternionを設定する。
		/// </summary>
		/// <param name="quat">回転クォータニオン</param>
		void SetRotationQuaternion(const Quaternion& quat) { transform_.rotationQuat = quat; transform_.useQuaternion = true; }

		/// <summary>
		/// Translateを設定する。
		/// </summary>
		/// <param name="translate">translate</param>
		void SetTranslate(const Vector3& translate) { transform_.translate = translate; }

		/// <summary>
		/// カメラを設定する。
		/// </summary>
		/// <param name="camera">使用するカメラ</param>
		void SetCamera(Camera* camera) { this->camera_ = camera; }

		/// <summary>
		/// Directionalライト色を設定する。
		/// </summary>
		/// <param name="color">色（RGBA）</param>
		void SetDirectionalLightColor(const Vector4& color);

		/// <summary>
		/// Directionalライト方向を設定する。
		/// </summary>
		/// <param name="direction">方向ベクトル</param>
		void SetDirectionalLightDirection(const Vector3& direction);

		/// <summary>
		/// DirectionalライトIntensityを設定する。
		/// </summary>
		/// <param name="intensity">intensity</param>
		void SetDirectionalLightIntensity(float intensity);

		/// <summary>
		/// Parentを設定する。
		/// </summary>
		/// <param name="parent">parent</param>
		void SetParent(const Object3d* parent) { parent_ = parent; }

		/// <summary>
		/// Parentを取得する。
		/// </summary>
		/// <returns>取得したParent。</returns>
		const Object3d* GetParent() const { return parent_; }

		// PointLight setters
		void SetPointLightColor(const Vector4& color);

		/// <summary>
		/// Pointライト位置を設定する。
		/// </summary>
		/// <param name="position">座標</param>
		void SetPointLightPosition(const Vector3& position);

		/// <summary>
		/// PointライトIntensityを設定する。
		/// </summary>
		/// <param name="intensity">intensity</param>
		void SetPointLightIntensity(float intensity);

		/// <summary>
		/// Pointライト半径を設定する。
		/// </summary>
		/// <param name="radius">半径</param>
		void SetPointLightRadius(float radius);

		/// <summary>
		/// PointライトDecryを設定する。
		/// </summary>
		/// <param name="decry">decry</param>
		void SetPointLightDecry(float decry);

		// SpotLight setters
		void SetSpotLightColor(const Vector4& color);

		/// <summary>
		/// Spotライト位置を設定する。
		/// </summary>
		/// <param name="position">座標</param>
		void SetSpotLightPosition(const Vector3& position);

		/// <summary>
		/// Spotライト方向を設定する。
		/// </summary>
		/// <param name="direction">方向ベクトル</param>
		void SetSpotLightDirection(const Vector3& direction);

		/// <summary>
		/// SpotライトIntensityを設定する。
		/// </summary>
		/// <param name="intensity">intensity</param>
		void SetSpotLightIntensity(float intensity);

		/// <summary>
		/// Spotライト距離計算を設定する。
		/// </summary>
		/// <param name="distance">distance</param>
		void SetSpotLightDistance(float distance);

		/// <summary>
		/// SpotライトDecayを設定する。
		/// </summary>
		/// <param name="decay">decay</param>
		void SetSpotLightDecay(float decay);

		/// <summary>
		/// SpotライトAngleDegを設定する。
		/// </summary>
		/// <param name="angleDeg">angleDeg</param>
		void SetSpotLightAngleDeg(float angleDeg);


		/// <summary>
		/// モデルを取得する。
		/// </summary>
		/// <returns>取得したモデル。</returns>
		inline Model* GetModel() const { return model_; }

		/// <summary>
		/// Environmentテクスチャインデックスを設定する。
		/// </summary>
		/// <param name="index">インデックス</param>
		void SetEnvironmentTextureIndex(uint32_t index) { this->environmentTextureIndex_ = index; }

		/// <summary>
		/// EnvironmentCoefficientを設定する。
		/// </summary>
		/// <param name="coefficient">coefficient</param>
		void SetEnvironmentCoefficient(float coefficient);

		/// <summary>
		/// 有効化Lightingを設定する。
		/// </summary>
		/// <param name="enable">有効化フラグ</param>
		void SetEnableLighting(bool enable);

		/// <summary>
		/// 選択Lightingsを設定する。
		/// </summary>
		/// <param name="v">設定値</param>
		void SetSelectLightings(int32_t v);

		/// <summary>
		/// 選択Lightingsを取得する。
		/// </summary>
		/// <returns>取得した選択Lightings。</returns>
		int32_t GetSelectLightings() const;

		/// <summary>
		/// Glitchパラメータを設定する。
		/// </summary>
		/// <param name="time">時間（秒）</param>
		/// <param name="intensity">intensity</param>
		void SetGlitchParams(float time, float intensity);

		/// <summary>
		/// Shininessを設定する。
		/// </summary>
		/// <param name="shininess">shininess</param>
		void SetShininess(float shininess);

		/// <summary>
		/// FresnelF0を設定する。
		/// </summary>
		/// <param name="fresnelF0">fresnelF0</param>
		void SetFresnelF0(float fresnelF0);

		// インスタンス固有マテリアルカラー設定
		void SetColor(const Vector4& color);

		/// <summary>
		/// 色を取得する。
		/// </summary>
		/// <returns>取得した色。</returns>
		Vector4 GetColor() const;

		/// <summary>
		/// 球体とメッシュコライダーの衝突判定を行う（軽量BVHによる高速化対応）。
		/// </summary>
		/// <param name="sphere">判定対象の球体</param>
		/// <param name="outResult">衝突結果の出力先（省略可）</param>
		/// <param name="anyHit">trueの場合は最初にヒットした時点で即座に返す</param>
		/// <returns>衝突している場合はtrue、それ以外はfalse。</returns>
		bool CheckCollisionWithSphere(const Sphere& sphere, CollisionResult* outResult = nullptr, bool anyHit = false) const;

		/// <summary>
		/// 衝突WithOBBの判定を行う。
		/// </summary>
		/// <param name="obb">obb</param>
		/// <param name="outResult">outResult</param>
		/// <param name="outTestedTriangles">outTestedTriangles</param>
		/// <param name="outHitTriangles">outヒットTriangles</param>
		/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
		bool CheckCollisionWithOBB(const OBB& obb, CollisionResult* outResult = nullptr, std::vector<Triangle>* outTestedTriangles = nullptr, std::vector<Triangle>* outHitTriangles = nullptr) const;

		/// <summary>
		/// Downのレイキャストを行う。
		/// </summary>
		/// <param name="x">x</param>
		/// <param name="z">z</param>
		/// <param name="startY">startY</param>
		/// <param name="outGroundY">outGroundY</param>
		/// <param name="outNormal">outNormal</param>
		/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
		bool RaycastDown(float x, float z, float startY, float* outGroundY, Vector3* outNormal = nullptr) const;

		/// <summary>
		/// メッシュColliderを保持しているかを判定する。
		/// </summary>
		/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
		bool HasMeshCollider() const { return hasMeshCollider_; }

		/// <summary>
		/// メッシュ全体を包むワールド空間AABB（Broad-Phase用）を取得する。
		/// </summary>
		/// <param name="outAABB">取得したAABBの出力先</param>
		/// <returns>メッシュコライダーが存在する場合はtrue、それ以外はfalse。</returns>
		bool GetMeshBroadAABB(AABB& outAABB) const {
			EnsureTriangles();
			if (!hasMeshCollider_) return false;
			outAABB = broadAABB_;
			return true;
		}

		/// <summary>
		/// メッシュTriangle個数を取得する。
		/// </summary>
		/// <returns>取得したメッシュTriangle個数。</returns>
		size_t GetMeshTriangleCount() const { EnsureTriangles(); return triangles_.size(); }

		/// <summary>
		/// 衝突有効状態を設定する。
		/// </summary>
		/// <param name="enable">有効化フラグ</param>
		void SetCollisionEnabled(bool enable) { isCollisionEnabled_ = enable; }

		/// <summary>
		/// 衝突有効状態かどうかを判定する。
		/// </summary>
		/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
		bool IsCollisionEnabled() const { return isCollisionEnabled_; }

		/// <summary>
		/// 名前を設定する。
		/// </summary>
		/// <param name="name">名前</param>
		void SetName(const std::string& name) { name_ = name; }

		/// <summary>
		/// 名前を取得する。
		/// </summary>
		/// <returns>取得した名前。</returns>
		const std::string& GetName() const { return name_; }

		/// <summary>
		/// BackgroundMountainを設定する。
		/// </summary>
		/// <param name="enable">有効化フラグ</param>
		void SetBackgroundMountain(bool enable) { isBackgroundMountain_ = enable; }

		/// <summary>
		/// BackgroundMountainかどうかを判定する。
		/// </summary>
		/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
		bool IsBackgroundMountain() const { return isBackgroundMountain_; }

		// バウンディング球の取得（カリング用）
		bool GetBoundingSphere(Vector3& outCenter, float& outRadius) const;

	private://メンバ関数

		/// <summary>
		/// 座標変換行列データの作成
		///	</summary>
		void CreateTransformationMatrixResource();

		/// <summary>
		/// 平行光源の作成
		/// </summary>
		void CreateDirectionalLight();

		/// <summary>
		/// ポイントライトの作成
		/// </summary>
		void CreatePointLight();

		/// <summary>
		/// スポットライトの作成
		/// </summary>
		void CreateSpotLight();

	private://メンバ変数

		// 環境マップ
		uint32_t environmentTextureIndex_ = 0;

		// 共通部分
		Object3dCommon* object3dCommon_ = nullptr;

		// DirectXCommon取得
		DirectXCommon* dxCommon_ = nullptr;

		WinApp* winApp_ = nullptr;

		Model* model_ = nullptr;

		Camera* camera_ = nullptr;

		const Object3d* parent_ = nullptr;

		// 変換行列リソース
		Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource_;
		// 変換行列データの仮想アドレス
		TransformationMatrix* transformationMatrixData_ = nullptr;


		//平行光源用のリソース
		Microsoft::WRL::ComPtr<ID3D12Resource> directionalLightResouerce_;
		//データを書き込む
		DirectionlLight* directionalLightData_ = nullptr;

		Microsoft::WRL::ComPtr<ID3D12Resource> cameraResource_;
		CameraForGPU* cameraData_ = nullptr;

		// ポイントライト用のリソース
		Microsoft::WRL::ComPtr<ID3D12Resource> pointLightResource_;
		// データを書き込む
		PointLight* pointLightData_ = nullptr;

		// スポットライト用のリソース
		Microsoft::WRL::ComPtr<ID3D12Resource> spotLightResource_;
		// データを書き込む
		SpotLight* spotLightData_ = nullptr;

		// インスタンス固有マテリアル用のリソース
		Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
		Model::Material* materialData_ = nullptr;
		bool hasCustomMaterial_ = false;

		Transform transform_;
		Matrix4x4 worldMatrix_;

		Transform cameraTransform_;

		/// <summary>
		/// メッシュコリジョン高速化用の軽量フラットBVHノード構造体。
		/// </summary>
		struct MeshBvhNode {
			AABB bounds{};
			uint32_t leftFirst = 0; // triCount > 0: triangles_ 開始インデックス / triCount == 0: 左子ノード番号（右子は +1）
			uint32_t triCount = 0;  // 0 なら内部ノード、1以上なら葉ノードの三角形数
		};

		// メッシュコリジョン用キャッシュデータ（軽量フラットBVHによる高速化）
		mutable std::vector<Triangle> triangles_;
		mutable std::vector<AABB> triAABBs_;
		mutable std::vector<MeshBvhNode> bvhNodes_;
		mutable AABB broadAABB_;
		mutable bool hasMeshCollider_ = false;
		mutable bool isTrianglesInitialized_ = false;
		bool isCollisionEnabled_ = true;
		std::string name_;
		bool isBackgroundMountain_ = false;

		/// <summary>
		/// Trianglesの保証を行う。
		/// </summary>
		void EnsureTriangles() const;

		/// <summary>
		/// 三角形リストから軽量フラットBVHと各三角形AABBを構築する。
		/// </summary>
		void BuildMeshBvh() const;
	};

} // namespace KHEngine
