#define NOMINMAX
#include "Application.h"
#include <Windows.h>
#include <combaseapi.h>
#include "KHEngine/Core/Utility/Log/Logger.h"
#include "KHEngine/Core/Utility/Crash/CrashDump.h"
#include "KHEngine/Core/Services/EngineServices.h"
#include "Game/Scene/GameSceneFactory.h"
#include <memory>

using namespace KHEngine;


void Application::Initialize()
{
    // エンジン基盤（ウィンドウ・DirectX・入力・音声など）を初期化
    KHFramework::Initialize();

    // 各シーンから参照できるよう主要サブシステムをサービスロケーターへ登録
    EngineServices* services = EngineServices::GetInstance();
    services->SetObject3dCommon(GetObject3dCommon());
    services->SetDirectXCommon(GetDxCommon());
    services->SetSrvManager(GetSrvManager());
    services->SetSpriteCommon(GetSpriteCommon());
    services->SetInput(GetInput());
    services->SetImGuiManager(GetImGuiManager());

    // シーン生成ファクトリを構築して登録
    sceneFactory_ = std::make_unique<GameSceneFactory>();
    services->SetSceneFactory(sceneFactory_.get());

    // シーンマネージャーを構築し、初期シーン（タイトル）へ遷移
    sceneManager_ = std::make_unique<SceneManager>();
    sceneManager_->SetSceneFactory(sceneFactory_.get());
    services->SetSceneManager(sceneManager_.get());

    sceneManager_->ChangeScene("TITLE");
}


void Application::Finalize()
{
    // 終了時のぶら下がり参照を防ぐため、先にサービスロケーターから解除
    EngineServices::GetInstance()->SetSceneManager(nullptr);

    // シーン側リソースをDirectX基盤より先に解放する
    if (sceneManager_)
    {
        sceneManager_.reset();
    }

    if (sceneFactory_)
    {
        sceneFactory_.reset();
    }

    // 最後にエンジン基盤を終了
    KHFramework::Finalize();
}


void Application::Update()
{
    // 入力・フレームタイマー等のエンジン基盤を更新
    KHFramework::Update();

    // アクティブシーンおよび遷移ステートを更新
    if (sceneManager_)
    {
        sceneManager_->Update();
    }
}


void Application::Draw()
{
    
    if (sceneManager_)
    {
        sceneManager_->Draw();
    }
}


void Application::DrawUI()
{
    if (sceneManager_)
    {
        sceneManager_->DrawUI();
    }
}


void Application::DrawTransition()
{
    if (sceneManager_)
    {
        sceneManager_->DrawTransition();
    }
}
