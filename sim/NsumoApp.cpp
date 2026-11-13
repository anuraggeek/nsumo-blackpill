#include "NsumoApp.h"
#include "SceneMenu.h"
#include "NsumoScene.h"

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
    (void)keyEvent;
}

void NsumoApp::onFixedUpdate()
{
}
