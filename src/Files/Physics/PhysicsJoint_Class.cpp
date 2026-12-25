// ============================================================================
// Files/Physics/PhysicsJoint_Class.cpp
// Physics joint factory, motor toggling, and polymorphic GML joint property
// get/set dispatch across all Box2D joint types.
// ============================================================================

#include "Platform/common.h"
#include "Platform/Hash.h"
#include "Files/Run/Run_Global.h"
#include "Files/Room/Room_Class.h"
#include "Files/Physics/PhysicsJoint_Class.h"
#include "Files/Physics/PhysicsWorld_Class.h"

static const float kJointPi = 3.1415927f;

// ============================================================================
// Static factory state (PhysicsJoint_Class.cpp:153)
// ============================================================================

unsigned int        CPhysicsJointFactory::ms_LastJointID = 0;
Hash<CPhysicsJoint> CPhysicsJointFactory::ms_Joints(512);

// ============================================================================
// CPhysicsJointFactory::CreateJoint (0x006c7e90)
// ============================================================================

CPhysicsJoint* CPhysicsJointFactory::CreateJoint(CPhysicsWorld* _pWorld, const b2JointDef& _jointDef)
{
    b2Joint*       pJoint  = _pWorld->GetWorld()->CreateJoint(&_jointDef);
    unsigned int   jointID = GenerateNewJointID();
    CPhysicsJoint* pWrap   = new CPhysicsJoint(_pWorld, pJoint, (int)jointID);
    ms_Joints.Add(jointID, pWrap);
    return pWrap;
}

// ============================================================================
// CPhysicsJointFactory::DestroyJoint (0x006c7f50)
// ============================================================================

bool CPhysicsJointFactory::DestroyJoint(CPhysicsWorld* _pWorld, unsigned int _jointID)
{
    CPhysicsJoint* pWrap = ms_Joints.Find(_jointID);
    if (pWrap == NULL)
    {
        return false;
    }

    ms_Joints.Remove((unsigned int)pWrap->GetJointID());
    _pWorld->GetWorld()->DestroyJoint(pWrap->GetJoint());
    delete pWrap;
    return true;
}

// ============================================================================
// CPhysicsJointFactory::FindJoint(unsigned int) (0x006c8020)
// ============================================================================

CPhysicsJoint* CPhysicsJointFactory::FindJoint(unsigned int _jointID)
{
    return ms_Joints.Find(_jointID);
}

// ============================================================================
// CPhysicsJointFactory::FindJoint(b2Joint*) (0x006c8050)
// ============================================================================

CPhysicsJoint* CPhysicsJointFactory::FindJoint(b2Joint* _joint)
{
    Hash<CPhysicsJoint>::iterator it = ms_Joints.GetIterator();
    for (CPhysicsJoint* pCur = *it; pCur != NULL; pCur = it.Next())
    {
        if (pCur->GetJoint() == _joint)
        {
            return pCur;
        }
    }
    return NULL;
}

// ============================================================================
// CPhysicsJoint::EnableMotor (0x006c80f0)
// ============================================================================

void CPhysicsJoint::EnableMotor(bool _enable)
{
    if (m_pJoint == NULL)
    {
        return;
    }

    switch (m_pJoint->GetType())
    {
    case e_wheelJoint:
        m_pJoint->GetBodyA()->SetAwake(true);
        m_pJoint->GetBodyB()->SetAwake(true);
        ((b2WheelJoint*)m_pJoint)->EnableMotor(_enable);
        break;

    case e_prismaticJoint:
        m_pJoint->GetBodyA()->SetAwake(true);
        m_pJoint->GetBodyB()->SetAwake(true);
        ((b2PrismaticJoint*)m_pJoint)->EnableMotor(_enable);
        break;

    case e_revoluteJoint:
        m_pJoint->GetBodyA()->SetAwake(true);
        m_pJoint->GetBodyB()->SetAwake(true);
        ((b2RevoluteJoint*)m_pJoint)->EnableMotor(_enable);
        break;

    default:
        break;
    }
}

// ============================================================================
// CPhysicsJoint::GetValue (0x006c8210)
// ============================================================================

float CPhysicsJoint::GetValue(int _dataID)
{
    switch (_dataID)
    {
    case 0:
        return m_pJoint->GetAnchorA().x / Run_Room->GetPhysicsWorld()->GetPixelToMetreScale();

    case 1:
        return m_pJoint->GetAnchorA().y / Run_Room->GetPhysicsWorld()->GetPixelToMetreScale();

    case 2:
        return m_pJoint->GetAnchorB().x / Run_Room->GetPhysicsWorld()->GetPixelToMetreScale();

    case 3:
        return m_pJoint->GetAnchorB().y / Run_Room->GetPhysicsWorld()->GetPixelToMetreScale();

    case 4:
        return m_pJoint->GetReactionForce(1.0f / (float)Run_Room->GetPhysicsWorld()->GetUpdateSpeed()).x;

    case 5:
        return m_pJoint->GetReactionForce(1.0f / (float)Run_Room->GetPhysicsWorld()->GetUpdateSpeed()).y;

    case 6:
        return m_pJoint->GetReactionTorque(1.0f / (float)Run_Room->GetPhysicsWorld()->GetUpdateSpeed());

    case 7:
        switch (m_pJoint->GetType())
        {
        case e_wheelJoint:     return ((b2WheelJoint*)m_pJoint)->GetMotorSpeed();
        case e_prismaticJoint: return ((b2PrismaticJoint*)m_pJoint)->GetMotorSpeed();
        case e_revoluteJoint:  return ((b2RevoluteJoint*)m_pJoint)->GetMotorSpeed();
        default:               return 0.0f;
        }

    case 8:
        if (m_pJoint->GetType() == e_weldJoint)
        {
            return ((b2WeldJoint*)m_pJoint)->GetReferenceAngle();
        }
        if (m_pJoint->GetType() == e_revoluteJoint)
        {
            return ((b2RevoluteJoint*)m_pJoint)->GetJointAngle();
        }
        return 0.0f;

    case 9:
        if (m_pJoint->GetType() == e_wheelJoint)
        {
            return ((b2WheelJoint*)m_pJoint)->GetMotorTorque(1.0f / (float)m_pWorld->GetUpdateSpeed());
        }
        if (m_pJoint->GetType() == e_revoluteJoint)
        {
            return ((b2RevoluteJoint*)m_pJoint)->GetMotorTorque(1.0f / (float)m_pWorld->GetUpdateSpeed());
        }
        return 0.0f;

    case 10:
        if (m_pJoint->GetType() == e_wheelJoint)
        {
            return ((b2WheelJoint*)m_pJoint)->GetMaxMotorTorque();
        }
        if (m_pJoint->GetType() == e_revoluteJoint)
        {
            return ((b2RevoluteJoint*)m_pJoint)->GetMaxMotorTorque();
        }
        return 0.0f;

    case 11:
        if (m_pJoint->GetType() == e_wheelJoint)
        {
            return ((b2WheelJoint*)m_pJoint)->GetJointTranslation() / Run_Room->GetPhysicsWorld()->GetPixelToMetreScale();
        }
        if (m_pJoint->GetType() == e_prismaticJoint)
        {
            return ((b2PrismaticJoint*)m_pJoint)->GetJointTranslation() / Run_Room->GetPhysicsWorld()->GetPixelToMetreScale();
        }
        return 0.0f;

    case 12:
        if (m_pJoint->GetType() == e_wheelJoint)
        {
            return ((b2WheelJoint*)m_pJoint)->GetJointSpeed();
        }
        if (m_pJoint->GetType() == e_prismaticJoint)
        {
            return ((b2PrismaticJoint*)m_pJoint)->GetJointSpeed();
        }
        return 0.0f;

    case 13:
        if (m_pJoint->GetType() == e_prismaticJoint)
        {
            return ((b2PrismaticJoint*)m_pJoint)->GetMotorForce(1.0f / (float)m_pWorld->GetUpdateSpeed());
        }
        return 0.0f;

    case 14:
        if (m_pJoint->GetType() == e_prismaticJoint)
        {
            return ((b2PrismaticJoint*)m_pJoint)->GetMaxMotorForce();
        }
        return 0.0f;

    case 15:
        if (m_pJoint->GetType() == e_distanceJoint)
        {
            return ((b2DistanceJoint*)m_pJoint)->GetLength() / Run_Room->GetPhysicsWorld()->GetPixelToMetreScale();
        }
        if (m_pJoint->GetType() == e_pulleyJoint)
        {
            return ((b2PulleyJoint*)m_pJoint)->GetLengthA() / Run_Room->GetPhysicsWorld()->GetPixelToMetreScale();
        }
        return 0.0f;

    case 16:
        if (m_pJoint->GetType() == e_pulleyJoint)
        {
            return ((b2PulleyJoint*)m_pJoint)->GetLengthB() / Run_Room->GetPhysicsWorld()->GetPixelToMetreScale();
        }
        return 0.0f;

    case 17:
        if (m_pJoint->GetType() == e_weldJoint)
        {
            return ((b2WeldJoint*)m_pJoint)->GetDampingRatio();
        }
        if (m_pJoint->GetType() == e_wheelJoint)
        {
            return ((b2WheelJoint*)m_pJoint)->GetSpringDampingRatio();
        }
        if (m_pJoint->GetType() == e_distanceJoint)
        {
            return ((b2DistanceJoint*)m_pJoint)->GetDampingRatio();
        }
        return 0.0f;

    case 18:
        if (m_pJoint->GetType() == e_weldJoint)
        {
            return ((b2WeldJoint*)m_pJoint)->GetFrequency();
        }
        if (m_pJoint->GetType() == e_wheelJoint)
        {
            return ((b2WheelJoint*)m_pJoint)->GetSpringFrequencyHz();
        }
        if (m_pJoint->GetType() == e_distanceJoint)
        {
            return ((b2DistanceJoint*)m_pJoint)->GetFrequency();
        }
        return 0.0f;

    case 19:
        if (m_pJoint->GetType() == e_revoluteJoint)
        {
            return (((b2RevoluteJoint*)m_pJoint)->GetLowerLimit() * 180.0f) / kJointPi;
        }
        return 0.0f;

    case 20:
        if (m_pJoint->GetType() == e_revoluteJoint)
        {
            return (((b2RevoluteJoint*)m_pJoint)->GetUpperLimit() * 180.0f) / kJointPi;
        }
        return 0.0f;

    case 21:
        if (m_pJoint->GetType() == e_revoluteJoint)
        {
            return (float)((b2RevoluteJoint*)m_pJoint)->IsLimitEnabled();
        }
        return 0.0f;

    case 22:
        if (m_pJoint->GetType() == e_ropeJoint)
        {
            return ((b2RopeJoint*)m_pJoint)->GetMaxLength() / Run_Room->GetPhysicsWorld()->GetPixelToMetreScale();
        }
        return 0.0f;

    case 23:
        if (m_pJoint->GetType() == e_frictionJoint)
        {
            return ((b2FrictionJoint*)m_pJoint)->GetMaxTorque();
        }
        return 0.0f;

    case 24:
        if (m_pJoint->GetType() == e_frictionJoint)
        {
            return ((b2FrictionJoint*)m_pJoint)->GetMaxForce();
        }
        return 0.0f;

    default:
        return 0.0f;
    }
}

// ============================================================================
// CPhysicsJoint::SetValue (0x006c8710)
// ============================================================================

void CPhysicsJoint::SetValue(int _dataID, float _value)
{
    switch (_dataID)
    {
    case 7:
        switch (m_pJoint->GetType())
        {
        case e_wheelJoint:
            m_pJoint->GetBodyA()->SetAwake(true);
            m_pJoint->GetBodyB()->SetAwake(true);
            ((b2WheelJoint*)m_pJoint)->SetMotorSpeed(_value);
            break;
        case e_prismaticJoint:
            m_pJoint->GetBodyA()->SetAwake(true);
            m_pJoint->GetBodyB()->SetAwake(true);
            ((b2PrismaticJoint*)m_pJoint)->SetMotorSpeed(_value);
            break;
        case e_revoluteJoint:
            m_pJoint->GetBodyA()->SetAwake(true);
            m_pJoint->GetBodyB()->SetAwake(true);
            ((b2RevoluteJoint*)m_pJoint)->SetMotorSpeed(_value);
            break;
        default:
            break;
        }
        break;

    case 10:
        if (m_pJoint->GetType() == e_wheelJoint)
        {
            ((b2WheelJoint*)m_pJoint)->SetMaxMotorTorque(_value);
        }
        else if (m_pJoint->GetType() == e_revoluteJoint)
        {
            ((b2RevoluteJoint*)m_pJoint)->SetMaxMotorTorque(_value);
        }
        break;

    case 14:
        if (m_pJoint->GetType() == e_prismaticJoint)
        {
            ((b2PrismaticJoint*)m_pJoint)->SetMaxMotorForce(_value);
        }
        break;

    case 15:
        if (m_pJoint->GetType() == e_distanceJoint)
        {
            ((b2DistanceJoint*)m_pJoint)->SetLength(_value);
        }
        break;

    case 17:
        if (m_pJoint->GetType() == e_weldJoint)
        {
            ((b2WeldJoint*)m_pJoint)->SetDampingRatio(_value);
        }
        else if (m_pJoint->GetType() == e_wheelJoint)
        {
            ((b2WheelJoint*)m_pJoint)->SetSpringDampingRatio(_value);
        }
        else if (m_pJoint->GetType() == e_distanceJoint)
        {
            ((b2DistanceJoint*)m_pJoint)->SetDampingRatio(_value);
        }
        break;

    case 18:
        if (m_pJoint->GetType() == e_weldJoint)
        {
            ((b2WeldJoint*)m_pJoint)->SetFrequency(_value);
        }
        else if (m_pJoint->GetType() == e_wheelJoint)
        {
            ((b2WheelJoint*)m_pJoint)->SetSpringFrequencyHz(_value);
        }
        else if (m_pJoint->GetType() == e_distanceJoint)
        {
            ((b2DistanceJoint*)m_pJoint)->SetFrequency(_value);
        }
        break;

    case 19:
        if (m_pJoint->GetType() == e_revoluteJoint)
        {
            b2RevoluteJoint* pRev  = (b2RevoluteJoint*)m_pJoint;
            float32          upper = pRev->GetUpperLimit();
            pRev->SetLimits((_value * kJointPi) / 180.0f, upper);
        }
        break;

    case 20:
        if (m_pJoint->GetType() == e_revoluteJoint)
        {
            b2RevoluteJoint* pRev  = (b2RevoluteJoint*)m_pJoint;
            float32          lower = pRev->GetLowerLimit();
            pRev->SetLimits(lower, (_value * kJointPi) / 180.0f);
        }
        break;

    case 21:
        if (m_pJoint->GetType() == e_revoluteJoint)
        {
            ((b2RevoluteJoint*)m_pJoint)->EnableLimit(_value > 0.5f);
        }
        break;

    case 22:
        if (m_pJoint->GetType() == e_ropeJoint)
        {
            ((b2RopeJoint*)m_pJoint)->SetMaxLength(_value);
        }
        break;

    case 23:
        if (m_pJoint->GetType() == e_frictionJoint)
        {
            ((b2FrictionJoint*)m_pJoint)->SetMaxTorque(_value);
        }
        break;

    case 24:
        if (m_pJoint->GetType() == e_frictionJoint)
        {
            ((b2FrictionJoint*)m_pJoint)->SetMaxForce(_value);
        }
        break;

    default:
        break;
    }
}
