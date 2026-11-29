#include "NsumoApp.h"
#include "SceneMenu.h"
#include "NsumoScene.h"
#include "controller/sim_ir_remote.h"

NsumoApp::NsumoApp() :
    Application("nsumo_sim")
{
    m_sceneMenu->registerScene<NsumoScene>("Nsumo Black Pill");
    m_sceneMenu->setCurrentScene("Nsumo Black Pill");
}

NsumoApp::~NsumoApp()
{
}

void NsumoApp::onKeyEvent(const Event::Key &keyEvent)
{
    if (keyEvent.code == Event::KeyCode::Space && keyEvent.action == Event::KeyAction::Press) {
        sim_ir_remote_press_ok();
    }
}

void NsumoApp::onFixedUpdate()
{
}
