#include "NsumoScene.h"
#include "components/KeyboardController.h"
#include "robots/Sumobot.h"
#include "playgrounds/Dohyo.h"
#include "controller/NsumoMicrocontroller.h"

namespace {

/* ---- Tune these to match the real robot (Episode #27) ---- */
constexpr float bodyWidth = 0.075f;      /* m, without wheels */
constexpr float bodyLength = 0.10f;      /* m */
constexpr float bodyMass = 0.30f;        /* kg, weigh the finished robot */
constexpr float wheelWidth = 0.0125f;    /* m, body + 2 wheels = 10 cm */
constexpr float wheelDiameter = 0.043f;  /* m, use 0.032f for the 32 mm wheels */
constexpr float wheelMass = 0.01f;       /* kg */
/* N20 6 V 400 RPM, roughly: stall torque / voltage and stall torque / no-load speed */
constexpr float motorVoltageInConstant = 0.0084f;
constexpr float motorAngularSpeedConstant = 0.0075f;
constexpr float motorMaxVoltage = 6.0f;
/* Angle of the left and right VL53L0X from straight ahead (radians, 0.52 = 30 degrees) */
constexpr float sideSensorAngle = 0.52f;
constexpr float rangeSensorMaxDistance = 0.75f; /* m, keep in sync with sim_drivers/vl53l0x.c */
constexpr float rangeSensorUpdateRate = 0.03f; /* s, VL53L0X measures about every 30 ms */
constexpr float lineSensorUpdateRate = 0.01f;  /* s */
constexpr float twoPi = 6.2832f;
/* Dohyo: 77 cm across including the 2.5 cm white border */
constexpr float dohyoOuterRadius = 0.385f;
constexpr float dohyoInnerRadius = dohyoOuterRadius - 0.025f;

/* The Black Pill Nsumo: 2 motors, 3 range sensors, 4 line sensors */
const Sumobot::Specification nsumoBlackPillSpec =
{
    bodyWidth, bodyLength,
    bodyMass,
    wheelWidth, wheelDiameter,
    wheelMass,
    0.15f,  /* Coloumb friction coefficient */
    25.0f,  /* Wheel sideway friction constant */
    motorVoltageInConstant,
    motorAngularSpeedConstant,
    motorMaxVoltage,
    40.0f,  /* Body angular damping */
    SimpleBotBody::Shape::Rectangle,
    SimpleBotBody::TextureType::SumobotPlated,
    WheelMotor::TextureType::Orange,
    {
        { Sumobot::WheelMotorIndex::Left,  { -(bodyWidth + wheelWidth) / 2, -bodyLength / 5 } },
        { Sumobot::WheelMotorIndex::Right, {  (bodyWidth + wheelWidth) / 2, -bodyLength / 5 } },
    },
    {
        { Sumobot::RangeSensorIndex::Left,  { -0.025f, bodyLength / 2 },
          { twoPi - sideSensorAngle, 0.0f, rangeSensorMaxDistance, rangeSensorUpdateRate } },
        { Sumobot::RangeSensorIndex::Front, {  0.000f, bodyLength / 2 },
          { 0.0f, 0.0f, rangeSensorMaxDistance, rangeSensorUpdateRate } },
        { Sumobot::RangeSensorIndex::Right, {  0.025f, bodyLength / 2 },
          { sideSensorAngle, 0.0f, rangeSensorMaxDistance, rangeSensorUpdateRate } },
    },
    {
        { Sumobot::LineDetectorIndex::FrontLeft,  { -bodyWidth / 2,  bodyLength / 2 }, { lineSensorUpdateRate } },
        { Sumobot::LineDetectorIndex::FrontRight, {  bodyWidth / 2,  bodyLength / 2 }, { lineSensorUpdateRate } },
        { Sumobot::LineDetectorIndex::BackLeft,   { -bodyWidth / 2, -bodyLength / 2 }, { lineSensorUpdateRate } },
        { Sumobot::LineDetectorIndex::BackRight,  {  bodyWidth / 2, -bodyLength / 2 }, { lineSensorUpdateRate } },
    }
};

/* The opponent is driven with the arrow keys */
class OpponentController : public KeyboardController
{
public:
    enum class Drive { Stop, Forward, Backward, Left, Right };

    OpponentController(Sumobot *sumobot) : m_sumobot(sumobot)
    {
        assert(sumobot != nullptr);
    }

    void setDrive(Drive drive)
    {
        const float maxVoltage = m_sumobot->getMotorMaxVoltage();
        float leftVoltage = 0.0f;
        float rightVoltage = 0.0f;
        switch (drive) {
        case Drive::Stop:
            break;
        case Drive::Forward:
            leftVoltage = rightVoltage = maxVoltage;
            break;
        case Drive::Backward:
            leftVoltage = rightVoltage = -maxVoltage;
            break;
        case Drive::Left:
            leftVoltage = -maxVoltage;
            rightVoltage = maxVoltage;
            break;
        case Drive::Right:
            leftVoltage = maxVoltage;
            rightVoltage = -maxVoltage;
            break;
        }
        *m_sumobot->getVoltageLine(Sumobot::WheelMotorIndex::FrontLeft) = leftVoltage;
        *m_sumobot->getVoltageLine(Sumobot::WheelMotorIndex::BackLeft) = leftVoltage;
        *m_sumobot->getVoltageLine(Sumobot::WheelMotorIndex::FrontRight) = rightVoltage;
        *m_sumobot->getVoltageLine(Sumobot::WheelMotorIndex::BackRight) = rightVoltage;
    }

    void onKeyEvent(const Event::Key &keyEvent) override
    {
        Drive drive = Drive::Stop;
        switch (keyEvent.code) {
        case Event::KeyCode::Up:
            drive = Drive::Forward;
            break;
        case Event::KeyCode::Down:
            drive = Drive::Backward;
            break;
        case Event::KeyCode::Left:
            drive = Drive::Left;
            break;
        case Event::KeyCode::Right:
            drive = Drive::Right;
            break;
        default:
            return;
        }
        if (keyEvent.action == Event::KeyAction::Press) {
            setDrive(drive);
        } else if (keyEvent.action == Event::KeyAction::Release) {
            setDrive(Drive::Stop);
        }
    }

    void onFixedUpdate(float stepTime) override
    {
        (void)stepTime;
    }

private:
    Sumobot *m_sumobot = nullptr;
};

/* A wheel that has left the dohyo has no grip any more */
void updateWheelGrip(Sumobot *sumobot, Sumobot::WheelMotorIndex wheel, float outsideRadius)
{
    if (glm::length(sumobot->getAbsoluteWheelPosition(wheel)) > outsideRadius) {
        sumobot->disableMotor(wheel);
    } else {
        sumobot->enableMotor(wheel);
    }
}

}

void NsumoScene::onFixedUpdate()
{
    /* Both robots lose drive on every wheel that has left the dohyo */
    updateWheelGrip(m_nsumo.get(), Sumobot::WheelMotorIndex::Left, dohyoOuterRadius);
    updateWheelGrip(m_nsumo.get(), Sumobot::WheelMotorIndex::Right, dohyoOuterRadius);
    updateWheelGrip(m_opponent.get(), Sumobot::WheelMotorIndex::FrontLeft, dohyoOuterRadius);
    updateWheelGrip(m_opponent.get(), Sumobot::WheelMotorIndex::FrontRight, dohyoOuterRadius);
    updateWheelGrip(m_opponent.get(), Sumobot::WheelMotorIndex::BackLeft, dohyoOuterRadius);
    updateWheelGrip(m_opponent.get(), Sumobot::WheelMotorIndex::BackRight, dohyoOuterRadius);
}

NsumoScene::NsumoScene() :
    Scene("Black Pill Nsumo. SPACE = IR remote OK (start, press again to stop). Arrow keys drive the opponent.",
          PhysicsWorld::Gravity::TopView,
          (1 / 1000.0f))
{
    const Dohyo::Specification dohyoSpec =
    {
        dohyoInnerRadius, /* Inner radius (m) */
        dohyoOuterRadius, /* Outer radius (m), the part between is the white border */
        Dohyo::TextureType::Scratched
    };
    m_dohyo = std::make_unique<Dohyo>(this, dohyoSpec, glm::vec2{ 0.0f, 0.0f });

    m_opponent = std::make_unique<Sumobot>(this,
            Sumobot::getBlueprintSpec(Sumobot::Blueprint::FourWheel),
            glm::vec2{ -0.15f, 0.15f }, 4.71f);
    m_keyboardController = std::make_unique<OpponentController>(m_opponent.get());
    m_opponent->setController(m_keyboardController.get());

    m_nsumo = std::make_unique<Sumobot>(this, nsumoBlackPillSpec, glm::vec2{ 0.20f, 0.0f }, 0.0f);
    m_nsumo->setDebug(true);

    Microcontroller::VoltageLines voltageLines;
    /* Assignment must match voltage_idx_e in controller/voltage_lines.h */
    voltageLines[Microcontroller::VoltageLine::A0] = { Microcontroller::VoltageLine::Type::Output, m_nsumo->getVoltageLine(Sumobot::WheelMotorIndex::Left) };
    voltageLines[Microcontroller::VoltageLine::A1] = { Microcontroller::VoltageLine::Type::Output, m_nsumo->getVoltageLine(Sumobot::WheelMotorIndex::Right) };
    voltageLines[Microcontroller::VoltageLine::A2] = { Microcontroller::VoltageLine::Type::Input, m_nsumo->getVoltageLine(Sumobot::LineDetectorIndex::FrontLeft) };
    voltageLines[Microcontroller::VoltageLine::A3] = { Microcontroller::VoltageLine::Type::Input, m_nsumo->getVoltageLine(Sumobot::LineDetectorIndex::FrontRight) };
    voltageLines[Microcontroller::VoltageLine::A4] = { Microcontroller::VoltageLine::Type::Input, m_nsumo->getVoltageLine(Sumobot::LineDetectorIndex::BackLeft) };
    voltageLines[Microcontroller::VoltageLine::A5] = { Microcontroller::VoltageLine::Type::Input, m_nsumo->getVoltageLine(Sumobot::LineDetectorIndex::BackRight) };
    voltageLines[Microcontroller::VoltageLine::A6] = { Microcontroller::VoltageLine::Type::Input, m_nsumo->getVoltageLine(Sumobot::RangeSensorIndex::Left) };
    voltageLines[Microcontroller::VoltageLine::A7] = { Microcontroller::VoltageLine::Type::Input, m_nsumo->getVoltageLine(Sumobot::RangeSensorIndex::Front) };
    voltageLines[Microcontroller::VoltageLine::B0] = { Microcontroller::VoltageLine::Type::Input, m_nsumo->getVoltageLine(Sumobot::RangeSensorIndex::Right) };
    m_microcontroller = std::make_unique<NsumoMicrocontroller>(voltageLines);
    m_nsumo->setController(m_microcontroller.get());
    m_microcontroller->start();
}

NsumoScene::~NsumoScene()
{
}
