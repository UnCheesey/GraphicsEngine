#include "Engine.h"
#include "Core/File.h"
#include "Resources/ResourceManager.h"

//#define RTT
#define POST_RTT

using namespace nu;

int main() {
    // SET DIRECTORY -- Files use namespace fe::
    fe::SetWorkingDirectory("Assets");

    // INITIALIZATION
    Engine::Get().Initialize();

    auto& renderer = Engine::Get().GetRenderer();

    auto colorTexture = std::make_shared<Texture>();
    colorTexture->Create(
        renderer.GetWidth(),
        renderer.GetHeight(),
        SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
        SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
        renderer
    );

    auto rttColorTexture = std::make_shared<Texture>();
    rttColorTexture->Create(
        renderer.GetWidth(),
        renderer.GetHeight(),
        SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
        SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
        renderer);

    Resources().AddResource("rtt_texture", rttColorTexture);
    Resources().AddResource("render_texture", colorTexture);

    auto depthTexture = std::make_shared<Texture>();
    depthTexture->Create(
        renderer.GetWidth(),
        renderer.GetHeight(),
        SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
        SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
        renderer
    );

    Scene scene;
    scene.Load("scenes/scene-final.json");
   
    // MAIN LOOP
    bool quit = false;
    while (!quit) {

        // UPDATE
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            Engine::Get().GetEditor().ProcessEvent(event);
            if (event.type == SDL_EVENT_QUIT) {
                quit = true;
            }

            if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_ESCAPE) {
                quit = true;
            }
        }        
                        
        // ENGINE
        Engine::Get().Update();
        float dt = Engine::Get().GetTime().GetDeltaTime();
        float time = Engine::Get().GetTime().GetTime();

        // SCENE
        scene.Update(dt);

        // EDITOR
        Engine::Get().GetEditor().BeginFrame();
        Engine::Get().GetEditor().Update(scene);

        // RENDER
#ifdef RTT
        if (renderer.BeginFrame())
        {
            scene.GetActorByName("CameraA")->SetActive(false);
            scene.GetActorByName("CameraB")->SetActive(true);
            scene.GetActorByName("Cube")->SetActive(false);

            // RENDER TO TEXTURE
            renderer.BeginRenderPass(*colorTexture, *depthTexture);
            scene.Draw(renderer);
            Engine::Get().GetRenderer().EndRenderPass();

            scene.GetActorByName("CameraA")->SetActive(true);
            scene.GetActorByName("CameraB")->SetActive(false);
            scene.GetActorByName("Cube")->SetActive(true);


            // RENDER TO SCREEN
            renderer.BeginRenderPass();
            scene.Draw(renderer);
            Engine::Get().GetRenderer().EndRenderPass();

            Engine::Get().GetEditor().Draw(renderer);
            renderer.EndFrame();
        }
#elif defined(POST_PROCESS)
        if (renderer.BeginFrame())
        {
            auto postProcess = scene.GetActorByName("PostProcess");
            // RENDER TO TEXTURE
            postProcess->SetActive(false);
            renderer.BeginRenderPass(*colorTexture, *depthTexture);
            scene.Draw(renderer);
            renderer.EndRenderPass();

            // RENDER TO SCREEN
            postProcess->SetActive(true);
            renderer.BeginRenderPass();
            postProcess->Draw(renderer);
            renderer.EndRenderPass();

            Engine::Get().GetEditor().Draw(renderer);
            renderer.EndFrame();
        }
#elif defined(POST_RTT)
        if (renderer.BeginFrame())
        {
            auto postProcess = scene.GetActorByName("PostProcess");
            postProcess->SetActive(false);

            scene.GetActorByName("CameraA")->SetActive(false);
            scene.GetActorByName("CameraB")->SetActive(true);
            scene.GetActorByName("Cube")->SetActive(false);

            renderer.BeginRenderPass(*rttColorTexture, *depthTexture);
            scene.Draw(renderer);
            renderer.EndRenderPass();

            scene.GetActorByName("CameraA")->SetActive(true);
            scene.GetActorByName("CameraB")->SetActive(false);
            scene.GetActorByName("Cube")->SetActive(true);

            renderer.BeginRenderPass(*colorTexture, *depthTexture);
            scene.Draw(renderer);
            renderer.EndRenderPass();

            postProcess->SetActive(true);
            renderer.BeginRenderPass();
            postProcess->Draw(renderer);
            renderer.EndRenderPass();

            Engine::Get().GetEditor().Draw(renderer);
            renderer.EndFrame();
        }

#else
        if (renderer.BeginFrame())
        {
            renderer.BeginRenderPass();

            scene.Draw(renderer);

            Engine::Get().GetRenderer().EndRenderPass();
            Engine::Get().GetEditor().Draw(renderer);

            renderer.EndFrame();
        }
#endif
    }

    // SHUTDOWN
    Engine::Get().Shutdown();    

    return 0;
}