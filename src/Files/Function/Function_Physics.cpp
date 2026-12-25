// ============================================================================
// Files/Function/Function_Physics.cpp
// Built-in GML Box2D / LiquidFun physics world, fixture, body, joint, debug
// render, and particle system functions (101 functions).
// ============================================================================

#include <stdio.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Code/Code_Main.h"
#include "Files/Code/Code_Function.h"
#include "Files/Code/Code_Error.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Object/Object_Class.h"
#include "Files/Object/Object_Main.h"
#include "Files/Room/Room_Class.h"
#include "Files/Run/Run_Global.h"
#include "Files/Sprite/Sprite_Main.h"
#include "Files/Buffer/Buffer_Manager.h"
#include "Files/Support/Support_Data_Structures.h"
#include "Files/Physics/PhysicsFixture_Class.h"
#include "Files/Physics/PhysicsJoint_Class.h"
#include "Files/Physics/PhysicsObject_Class.h"
#include "Files/Physics/PhysicsWorld_Class.h"

// ============================================================================
// Instance lookup helper (0x0070e820)
// ============================================================================

CInstance* Object_GetInstance(int objindex, CInstance* selfinst, CInstance* otherinst)
{
    if (objindex == OBJECT_SELF)
    {
        return selfinst;
    }
    if (objindex == OBJECT_OTHER)
    {
        return otherinst;
    }
    if (objindex < 100000)
    {
        CObjectGM* pObj = Object_Data(objindex);
        if (pObj != NULL)
        {
            SLinkedList<CInstance>::iterator it = pObj->GetRecursiveIterator();
            return *it;
        }
        return NULL;
    }
    return CInstance::ms_ID2Instance.Find((unsigned int)objindex);
}

// ============================================================================
// Physics world creation & fixture construction
// ============================================================================

void F_PhysicsCreateWorld(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CRoom* pRoom = Run_Room;
    if (pRoom != NULL)
    {
        float scale = YYGetFloat(arg, 0);
        int defaultSpeed = g_isZeus ? (int)g_GameTimer.GetFPS() : pRoom->r_speed;
        if (pRoom->m_pPhysicsWorld != NULL)
        {
            pRoom->m_pPhysicsWorld->SetPixelToMetreScale(scale);
            pRoom->m_pPhysicsWorld->SetUpdateSpeed(defaultSpeed);
        }
        else
        {
            pRoom->m_pPhysicsWorld = new CPhysicsWorld(scale, defaultSpeed);
        }
    }
    else
    {
        Error_Show_Action("No room is available to create a physics world for", false);
    }
}

void F_PhysicsCreateFixture(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    CPhysicsFixture* pFixture = CPhysicsFixtureFactory::CreateFixture();
    Result.kind = VALUE_REAL;
    Result.val = (double)pFixture->GetFixtureID();
}

void F_PhysicsFixtureSetKinematic(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPhysicsFixture* pFixture = CPhysicsFixtureFactory::FindFixture((unsigned int)YYGetInt32(arg, 0));
    if (pFixture != NULL)
    {
        pFixture->SetKinematic();
    }
    else
    {
        Error_Show_Action("The physics fixture does not exist", false);
    }
}

void F_PhysicsFixtureSetAwake(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPhysicsFixture* pFixture = CPhysicsFixtureFactory::FindFixture((unsigned int)YYGetInt32(arg, 0));
    if (pFixture != NULL)
    {
        pFixture->SetAwake(YYGetBool(arg, 1));
    }
    else
    {
        Error_Show_Action("The physics fixture does not exist", false);
    }
}

void F_PhysicsFixtureSetCircleShape(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPhysicsFixture* pFixture = CPhysicsFixtureFactory::FindFixture((unsigned int)YYGetInt32(arg, 0));
    if (pFixture != NULL)
    {
        CPhysicsWorld* pWorld = Run_Room->m_pPhysicsWorld;
        if (pWorld != NULL)
        {
            float rad = YYGetFloat(arg, 1);
            pFixture->SetCircleShape(rad * pWorld->GetPixelToMetreScale());
        }
        else
        {
            Error_Show_Action("The current room does not have a physics world representation", false);
        }
    }
    else
    {
        Error_Show_Action("The physics fixture does not exist", false);
    }
}

void F_PhysicsFixtureSetBoxShape(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPhysicsFixture* pFixture = CPhysicsFixtureFactory::FindFixture((unsigned int)YYGetInt32(arg, 0));
    if (pFixture != NULL)
    {
        CPhysicsWorld* pWorld = Run_Room->m_pPhysicsWorld;
        if (pWorld != NULL)
        {
            float halfW = YYGetFloat(arg, 1) * pWorld->GetPixelToMetreScale();
            float halfH = YYGetFloat(arg, 2) * pWorld->GetPixelToMetreScale();
            pFixture->SetBoxShape(halfW, halfH);
        }
        else
        {
            Error_Show_Action("The current room does not have a physics world representation", false);
        }
    }
    else
    {
        Error_Show_Action("The physics fixture does not exist", false);
    }
}

void F_PhysicsFixtureSetEdgeShape(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPhysicsFixture* pFixture = CPhysicsFixtureFactory::FindFixture((unsigned int)YYGetInt32(arg, 0));
    if (pFixture != NULL)
    {
        CPhysicsWorld* pWorld = Run_Room->m_pPhysicsWorld;
        if (pWorld != NULL)
        {
            float x1 = YYGetFloat(arg, 1) * pWorld->GetPixelToMetreScale();
            float y1 = YYGetFloat(arg, 2) * pWorld->GetPixelToMetreScale();
            float x2 = YYGetFloat(arg, 3) * pWorld->GetPixelToMetreScale();
            float y2 = YYGetFloat(arg, 4) * pWorld->GetPixelToMetreScale();
            pFixture->SetEdgeShape(x1, y1, x2, y2);
        }
        else
        {
            Error_Show_Action("The current room does not have a physics world representation", false);
        }
    }
    else
    {
        Error_Show_Action("The physics fixture does not exist", false);
    }
}

void F_PhysicsFixtureSetPolygonShape(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPhysicsFixture* pFixture = CPhysicsFixtureFactory::FindFixture((unsigned int)YYGetInt32(arg, 0));
    if (pFixture != NULL)
    {
        pFixture->SetPolygonShape();
    }
    else
    {
        Error_Show_Action("The physics fixture does not exist", false);
    }
}

void F_PhysicsFixtureSetChainShape(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPhysicsFixture* pFixture = CPhysicsFixtureFactory::FindFixture((unsigned int)YYGetInt32(arg, 0));
    if (pFixture != NULL)
    {
        pFixture->SetChainShape(YYGetBool(arg, 1));
    }
    else
    {
        Error_Show_Action("The physics fixture does not exist", false);
    }
}

void F_PhysicsFixtureAddShapePoint(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPhysicsFixture* pFixture = CPhysicsFixtureFactory::FindFixture((unsigned int)YYGetInt32(arg, 0));
    if (pFixture != NULL)
    {
        CPhysicsWorld* pWorld = Run_Room->m_pPhysicsWorld;
        if (pWorld != NULL)
        {
            float x = YYGetFloat(arg, 1) * pWorld->GetPixelToMetreScale();
            float y = YYGetFloat(arg, 2) * pWorld->GetPixelToMetreScale();
            if (!pFixture->AddShapePoint(x, y))
            {
                Error_Show_Action(
                    "The fixture must be a polygon shape, convex, ordered clockwise and have no more than 8 points",
                    false);
            }
        }
        else
        {
            Error_Show_Action("The current room does not have a physics world representation", false);
        }
    }
    else
    {
        Error_Show_Action("The physics fixture does not exist", false);
    }
}

// ============================================================================
// Fixture binding & properties
// ============================================================================

static int Command_PhysicsBindFixture(CInstance* selfinst, int _fixture, int _objind, float _xoffs, float _yoffs)
{
    CPhysicsFixture* pFixture = CPhysicsFixtureFactory::FindFixture((unsigned int)_fixture);
    if (pFixture == NULL)
    {
        Error_Show_Action("The physics fixture does not exist", false);
        return -1;
    }

    if (Run_Room == NULL || Run_Room->m_pPhysicsWorld == NULL)
    {
        Error_Show_Action("Cannot bind a fixture if no physics world exists for the current room", false);
        return -1;
    }

    int ret = -1;
    WithObjIterator it(_objind, selfinst, selfinst, false);
    while (*it != NULL)
    {
        CInstance* pInst = *it;
        if (!pInst->i_marked && !pInst->i_deactivated)
        {
            ret = Run_Room->m_pPhysicsWorld->CreateBody(pFixture, pInst, _xoffs, _yoffs);
        }
        it.Next();
    }
    return ret;
}

void F_PhysicsBindFixture(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    int fixture = YYGetInt32(arg, 0);
    int objind = YYGetInt32(arg, 1);
    Result.val = (double)Command_PhysicsBindFixture(selfinst, fixture, objind, 0.0f, 0.0f);
}

void F_PhysicsBindFixtureExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    int fixture = YYGetInt32(arg, 0);
    int objind = YYGetInt32(arg, 1);
    float xoffs = YYGetFloat(arg, 2);
    float yoffs = YYGetFloat(arg, 3);
    Result.val = (double)Command_PhysicsBindFixture(selfinst, fixture, objind, xoffs, yoffs);
}

void F_PhysicsFixtureSetDensity(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPhysicsFixture* pFixture = CPhysicsFixtureFactory::FindFixture((unsigned int)YYGetInt32(arg, 0));
    if (pFixture != NULL)
    {
        pFixture->SetDensity(YYGetFloat(arg, 1));
    }
    else
    {
        Error_Show_Action("The physics fixture does not exist", false);
    }
}

void F_PhysicsFixtureSetRestitution(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPhysicsFixture* pFixture = CPhysicsFixtureFactory::FindFixture((unsigned int)YYGetInt32(arg, 0));
    if (pFixture != NULL)
    {
        pFixture->SetRestitution(YYGetFloat(arg, 1));
    }
    else
    {
        Error_Show_Action("The physics fixture does not exist", false);
    }
}

void F_PhysicsFixtureSetFriction(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPhysicsFixture* pFixture = CPhysicsFixtureFactory::FindFixture((unsigned int)YYGetInt32(arg, 0));
    if (pFixture != NULL)
    {
        pFixture->SetFriction(YYGetFloat(arg, 1));
    }
    else
    {
        Error_Show_Action("The physics fixture does not exist", false);
    }
}

void F_PhysicsFixtureSetCollisionGroup(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPhysicsFixture* pFixture = CPhysicsFixtureFactory::FindFixture((unsigned int)YYGetInt32(arg, 0));
    if (pFixture != NULL)
    {
        pFixture->SetCollisionGroup(YYGetInt32(arg, 1));
    }
    else
    {
        Error_Show_Action("The physics fixture does not exist", false);
    }
}

void F_PhysicsFixtureSetSensor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPhysicsFixture* pFixture = CPhysicsFixtureFactory::FindFixture((unsigned int)YYGetInt32(arg, 0));
    if (pFixture != NULL)
    {
        pFixture->SetSensor(YYGetBool(arg, 1));
    }
    else
    {
        Error_Show_Action("The physics fixture does not exist", false);
    }
}

void F_PhysicsFixtureLinearDamping(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPhysicsFixture* pFixture = CPhysicsFixtureFactory::FindFixture((unsigned int)YYGetInt32(arg, 0));
    if (pFixture != NULL)
    {
        pFixture->SetLinearDamping(YYGetFloat(arg, 1));
    }
    else
    {
        Error_Show_Action("The physics fixture does not exist", false);
    }
}

void F_PhysicsFixtureAngularDamping(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPhysicsFixture* pFixture = CPhysicsFixtureFactory::FindFixture((unsigned int)YYGetInt32(arg, 0));
    if (pFixture != NULL)
    {
        pFixture->SetAngularDamping(YYGetFloat(arg, 1));
    }
    else
    {
        Error_Show_Action("The physics fixture does not exist", false);
    }
}

// ============================================================================
// Body forces, impulses, mass, overlap & bound fixture properties
// ============================================================================

void F_PhysicsSetMass(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    CPhysicsObject* pPhys = selfinst->m_pPhysicsObject;
    if (pPhys != NULL)
    {
        if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
        {
            float scale = Run_Room->m_pPhysicsWorld->GetPixelToMetreScale();
            float mass = YYGetFloat(arg, 0);
            float cx = YYGetFloat(arg, 1);
            float cy = YYGetFloat(arg, 2);
            float inertia = YYGetFloat(arg, 3);
            pPhys->SetMass(mass, cx * scale, cy * scale, inertia);
        }
        else
        {
            Error_Show_Action("The current room does not have a physics world representation", false);
        }
    }
    else
    {
        Error_Show_Action("The instance does not have an associated physics representation", false);
    }
}

void F_PhysicsApplyTorque(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    CPhysicsObject* pPhys = selfinst->m_pPhysicsObject;
    if (pPhys != NULL)
    {
        pPhys->ApplyTorque(YYGetFloat(arg, 0));
    }
    else
    {
        Error_Show_Action("The instance does not have an associated physics representation", false);
    }
}

void F_PhysicsApplyForce(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    CPhysicsObject* pPhys = selfinst->m_pPhysicsObject;
    if (pPhys != NULL)
    {
        if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
        {
            float scale = Run_Room->m_pPhysicsWorld->GetPixelToMetreScale();
            float xpos = YYGetFloat(arg, 0);
            float ypos = YYGetFloat(arg, 1);
            float xforce = YYGetFloat(arg, 2);
            float yforce = YYGetFloat(arg, 3);
            pPhys->ApplyForce(xpos * scale, ypos * scale, xforce, yforce);
        }
        else
        {
            Error_Show_Action("The current room does not have a physics world representation", false);
        }
    }
    else
    {
        Error_Show_Action("The instance does not have an associated physics representation", false);
    }
}

void F_PhysicsApplyImpulse(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    CPhysicsObject* pPhys = selfinst->m_pPhysicsObject;
    if (pPhys != NULL)
    {
        if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
        {
            float scale = Run_Room->m_pPhysicsWorld->GetPixelToMetreScale();
            float xpos = YYGetFloat(arg, 0);
            float ypos = YYGetFloat(arg, 1);
            float ximp = YYGetFloat(arg, 2);
            float yimp = YYGetFloat(arg, 3);
            pPhys->ApplyImpulse(xpos * scale, ypos * scale, ximp, yimp);
        }
        else
        {
            Error_Show_Action("The current room does not have a physics world representation", false);
        }
    }
    else
    {
        Error_Show_Action("The instance does not have an associated physics representation", false);
    }
}

void F_PhysicsApplyAngularImpulse(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    CPhysicsObject* pPhys = selfinst->m_pPhysicsObject;
    if (pPhys != NULL)
    {
        if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
        {
            pPhys->ApplyAngularImpulse(YYGetFloat(arg, 0));
        }
        else
        {
            Error_Show_Action("The current room does not have a physics world representation", false);
        }
    }
    else
    {
        Error_Show_Action("The instance does not have an associated physics representation", false);
    }
}

void F_PhysicsApplyLocalForce(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    CPhysicsObject* pPhys = selfinst->m_pPhysicsObject;
    if (pPhys != NULL)
    {
        if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
        {
            float scale = Run_Room->m_pPhysicsWorld->GetPixelToMetreScale();
            float xpos = YYGetFloat(arg, 0);
            float ypos = YYGetFloat(arg, 1);
            float xforce = YYGetFloat(arg, 2);
            float yforce = YYGetFloat(arg, 3);
            pPhys->ApplyLocalForce(xpos * scale, ypos * scale, xforce, yforce);
        }
        else
        {
            Error_Show_Action("The current room does not have a physics world representation", false);
        }
    }
    else
    {
        Error_Show_Action("The instance does not have an associated physics representation", false);
    }
}

void F_PhysicsApplyLocalImpulse(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc;
    CPhysicsObject* pPhys = selfinst->m_pPhysicsObject;
    if (pPhys != NULL)
    {
        if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
        {
            float scale = Run_Room->m_pPhysicsWorld->GetPixelToMetreScale();
            float xpos = YYGetFloat(arg, 0);
            float ypos = YYGetFloat(arg, 1);
            float ximp = YYGetFloat(arg, 2);
            float yimp = YYGetFloat(arg, 3);
            pPhys->ApplyLocalImpulse(xpos * scale, ypos * scale, ximp, yimp);
        }
        else
        {
            Error_Show_Action("The current room does not have a physics world representation", false);
        }
    }
    else
    {
        Error_Show_Action("The instance does not have an associated physics representation", false);
    }
}

void F_PhysicsTestOverlap(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = 0.0;
    if (selfinst->m_pPhysicsObject != NULL)
    {
        int objind = YYGetInt32(arg, 3);
        if (objind == OBJECT_SELF)
        {
            objind = selfinst->i_id;
        }
        if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
        {
            float scale = Run_Room->m_pPhysicsWorld->GetPixelToMetreScale();
            float instx = YYGetFloat(arg, 0) * scale;
            float insty = YYGetFloat(arg, 1) * scale;
            float angleDeg = YYGetFloat(arg, 2);
            WithObjIterator it(objind, selfinst, otherinst, false);
            while (*it != NULL)
            {
                CInstance* pOther = *it;
                if (!pOther->i_marked && !pOther->i_deactivated)
                {
                    if (Run_Room->m_pPhysicsWorld->TestOverlap(
                            selfinst,
                            pOther,
                            instx,
                            insty,
                            (angleDeg * 3.1415927f) / 180.0f))
                    {
                        Result.val = 1.0;
                        return;
                    }
                }
                it.Next();
            }
        }
        else
        {
            Error_Show_Action("The current room does not have a physics world representation", false);
        }
    }
    else
    {
        Error_Show_Action("The instance does not have an associated physics representation", false);
    }
}

void F_PhysicsRemoveFixture(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        int objind = YYGetInt32(arg, 0);
        int fixtureIdx = YYGetInt32(arg, 1);
        WithObjIterator it(objind, selfinst, otherinst, false);
        while (*it != NULL)
        {
            CInstance* pInst = *it;
            if (!pInst->i_marked && !pInst->i_deactivated)
            {
                if (pInst->m_pPhysicsObject != NULL)
                {
                    Result.val = pInst->m_pPhysicsObject->RemoveFixture(fixtureIdx) ? 1.0 : 0.0;
                }
            }
            it.Next();
        }
    }
    else
    {
        Error_Show_Action("Cannot bind a fixture if no physics world exists for the current room", false);
    }
}

void F_PhysicsGetFriction(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    CPhysicsObject* pPhys = selfinst->m_pPhysicsObject;
    if (pPhys != NULL)
    {
        Result.val = (double)pPhys->GetFriction(YYGetInt32(arg, 0));
    }
    else
    {
        Error_Show_Action("The instance does not have an associated physics representation", false);
    }
}

void F_PhysicsGetDensity(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    CPhysicsObject* pPhys = selfinst->m_pPhysicsObject;
    if (pPhys != NULL)
    {
        Result.val = (double)pPhys->GetDensity(YYGetInt32(arg, 0));
    }
    else
    {
        Error_Show_Action("The instance does not have an associated physics representation", false);
    }
}

void F_PhysicsGetRestitution(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    CPhysicsObject* pPhys = selfinst->m_pPhysicsObject;
    if (pPhys != NULL)
    {
        Result.val = (double)pPhys->GetRestitution(YYGetInt32(arg, 0));
    }
    else
    {
        Error_Show_Action("The instance does not have an associated physics representation", false);
    }
}

void F_PhysicsSetFriction(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = 0.0;
    CPhysicsObject* pPhys = selfinst->m_pPhysicsObject;
    if (pPhys != NULL)
    {
        int fixtureIdx = YYGetInt32(arg, 0);
        float friction = YYGetFloat(arg, 1);
        pPhys->SetFriction(fixtureIdx, friction);
    }
    else
    {
        Error_Show_Action("The instance does not have an associated physics representation", false);
    }
}

void F_PhysicsSetDensity(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = 0.0;
    CPhysicsObject* pPhys = selfinst->m_pPhysicsObject;
    if (pPhys != NULL)
    {
        int fixtureIdx = YYGetInt32(arg, 0);
        float density = YYGetFloat(arg, 1);
        pPhys->SetDensity(fixtureIdx, density);
    }
    else
    {
        Error_Show_Action("The instance does not have an associated physics representation", false);
    }
}

void F_PhysicsSetRestitution(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = 0.0;
    CPhysicsObject* pPhys = selfinst->m_pPhysicsObject;
    if (pPhys != NULL)
    {
        int fixtureIdx = YYGetInt32(arg, 0);
        float restitution = YYGetFloat(arg, 1);
        pPhys->SetRestitution(fixtureIdx, restitution);
    }
    else
    {
        Error_Show_Action("The instance does not have an associated physics representation", false);
    }
}

// ============================================================================
// Joint control & world parameters
// ============================================================================

void F_PhysicsJointEnableMotor(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPhysicsJoint* pJoint = CPhysicsJointFactory::FindJoint((unsigned int)YYGetInt32(arg, 0));
    if (pJoint != NULL)
    {
        pJoint->EnableMotor(YYGetBool(arg, 1));
    }
    else
    {
        Error_Show_Action("A joint does not exist", false);
    }
}

void F_PhysicsJointGetValue(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    CPhysicsJoint* pJoint = CPhysicsJointFactory::FindJoint((unsigned int)YYGetInt32(arg, 0));
    if (pJoint != NULL)
    {
        Result.val = (double)pJoint->GetValue(YYGetInt32(arg, 1));
    }
    else
    {
        Error_Show_Action("A joint does not exist", false);
    }
}

void F_PhysicsJointSetValue(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPhysicsJoint* pJoint = CPhysicsJointFactory::FindJoint((unsigned int)YYGetInt32(arg, 0));
    if (pJoint != NULL)
    {
        int dataID = YYGetInt32(arg, 1);
        float val = YYGetFloat(arg, 2);
        pJoint->SetValue(dataID, val);
    }
    else
    {
        Error_Show_Action("A joint does not exist", false);
    }
}

void F_PhysicsSetGravity(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CRoom* pRoom = Run_Room;
    if (pRoom != NULL)
    {
        if (pRoom->m_pPhysicsWorld != NULL)
        {
            float gx = YYGetFloat(arg, 0);
            float gy = YYGetFloat(arg, 1);
            pRoom->m_pPhysicsWorld->SetGravity(gx, gy);
        }
        else
        {
            Error_Show_Action("The current room does not have a physics world representation", false);
        }
    }
    else
    {
        Error_Show_Action("No room is available to create a physics world for", false);
    }
}

void F_PhysicsSetUpdateSpeed(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CRoom* pRoom = Run_Room;
    if (pRoom != NULL)
    {
        if (pRoom->m_pPhysicsWorld != NULL)
        {
            pRoom->m_pPhysicsWorld->SetUpdateSpeed(YYGetInt32(arg, 0));
        }
        else
        {
            Error_Show_Action("The current room does not have a physics world representation", false);
        }
    }
    else
    {
        Error_Show_Action("No room is available to create a physics world for", false);
    }
}

void F_PhysicsSetUpdateIterations(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CRoom* pRoom = Run_Room;
    if (pRoom != NULL)
    {
        if (pRoom->m_pPhysicsWorld != NULL)
        {
            pRoom->m_pPhysicsWorld->SetUpdateIterations(YYGetInt32(arg, 0));
        }
        else
        {
            Error_Show_Action("The current room does not have a physics world representation", false);
        }
    }
    else
    {
        Error_Show_Action("No room is available to create a physics world for", false);
    }
}

// ============================================================================
// Joint creation functions
// ============================================================================

void F_PhysicsCreateDistanceJoint(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;

    CInstance* pInstA = Object_GetInstance(YYGetInt32(arg, 0), selfinst, otherinst);
    if (pInstA == NULL)
    {
        char errstr[256] = { 0 };
        snprintf(errstr, sizeof(errstr), "Unable to find instance: %d", YYGetInt32(arg, 0));
        Error_Show_Action(errstr, false);
        return;
    }

    CInstance* pInstB = Object_GetInstance(YYGetInt32(arg, 1), selfinst, otherinst);
    if (pInstB == NULL)
    {
        char errstr[256] = { 0 };
        snprintf(errstr, sizeof(errstr), "Unable to find instance: %d", YYGetInt32(arg, 1));
        Error_Show_Action(errstr, false);
        return;
    }

    if (pInstA->m_pPhysicsObject != NULL && pInstB->m_pPhysicsObject != NULL)
    {
        if (Run_Room->m_pPhysicsWorld != NULL)
        {
            float xA = YYGetFloat(arg, 2);
            float yA = YYGetFloat(arg, 3);
            float xB = YYGetFloat(arg, 4);
            float yB = YYGetFloat(arg, 5);
            bool collideConnected = YYGetBool(arg, 6);
            Result.val = (double)Run_Room->m_pPhysicsWorld->CreateDistanceJoint(
                pInstA->m_pPhysicsObject,
                pInstB->m_pPhysicsObject,
                xA, yA, xB, yB, collideConnected);
            return;
        }
    }
    else if (Run_Room->m_pPhysicsWorld != NULL)
    {
        Error_Show_Action(
            "physics_joint_distance_create: An instance does not have an associated physics representation",
            false);
        return;
    }
    Error_Show_Action("The current room does not have a physics world representation", false);
}

void F_PhysicsCreateRopeJoint(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;

    CInstance* pInstA = Object_GetInstance(YYGetInt32(arg, 0), selfinst, otherinst);
    if (pInstA == NULL)
    {
        char errstr[256] = { 0 };
        snprintf(errstr, sizeof(errstr), "Unable to find instance: %d", YYGetInt32(arg, 0));
        Error_Show_Action(errstr, false);
        return;
    }

    CInstance* pInstB = Object_GetInstance(YYGetInt32(arg, 1), selfinst, otherinst);
    if (pInstB == NULL)
    {
        char errstr[256] = { 0 };
        snprintf(errstr, sizeof(errstr), "Unable to find instance: %d", YYGetInt32(arg, 1));
        Error_Show_Action(errstr, false);
        return;
    }

    if (pInstA->m_pPhysicsObject != NULL && pInstB->m_pPhysicsObject != NULL)
    {
        if (Run_Room->m_pPhysicsWorld != NULL)
        {
            float xA = YYGetFloat(arg, 2);
            float yA = YYGetFloat(arg, 3);
            float xB = YYGetFloat(arg, 4);
            float yB = YYGetFloat(arg, 5);
            float maxLength = YYGetFloat(arg, 6);
            bool collideConnected = YYGetBool(arg, 7);
            Result.val = (double)Run_Room->m_pPhysicsWorld->CreateRopeJoint(
                pInstA->m_pPhysicsObject,
                pInstB->m_pPhysicsObject,
                xA, yA, xB, yB, maxLength, collideConnected);
            return;
        }
    }
    else if (Run_Room->m_pPhysicsWorld != NULL)
    {
        Error_Show_Action(
            "physics_rope_distance_create: An instance does not have an associated physics representation",
            false);
        return;
    }
    Error_Show_Action("The current room does not have a physics world representation", false);
}

void F_PhysicsCreateRevoluteJoint(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;

    CInstance* pInstA = Object_GetInstance(YYGetInt32(arg, 0), selfinst, otherinst);
    if (pInstA == NULL)
    {
        char errstr[256] = { 0 };
        snprintf(errstr, sizeof(errstr), "Unable to find instance: %d", YYGetInt32(arg, 0));
        Error_Show_Action(errstr, false);
        return;
    }

    CInstance* pInstB = Object_GetInstance(YYGetInt32(arg, 1), selfinst, otherinst);
    if (pInstB == NULL)
    {
        char errstr[256] = { 0 };
        snprintf(errstr, sizeof(errstr), "Unable to find instance: %d", YYGetInt32(arg, 1));
        Error_Show_Action(errstr, false);
        return;
    }

    if (pInstA->m_pPhysicsObject != NULL && pInstB->m_pPhysicsObject != NULL)
    {
        if (Run_Room->m_pPhysicsWorld != NULL)
        {
            float xAnchor = YYGetFloat(arg, 2);
            float yAnchor = YYGetFloat(arg, 3);
            float lowerDeg = YYGetFloat(arg, 4);
            float upperDeg = YYGetFloat(arg, 5);
            bool useLimits = YYGetBool(arg, 6);
            float maxMotorTorque = YYGetFloat(arg, 7);
            float maxSpeed = YYGetFloat(arg, 8);
            bool useMotor = YYGetBool(arg, 9);
            bool collideConnected = YYGetBool(arg, 10);
            Result.val = (double)Run_Room->m_pPhysicsWorld->CreateRevoluteJoint(
                pInstA->m_pPhysicsObject,
                pInstB->m_pPhysicsObject,
                xAnchor,
                yAnchor,
                (lowerDeg * 3.1415927f) / 180.0f,
                (upperDeg * 3.1415927f) / 180.0f,
                useLimits,
                maxMotorTorque,
                maxSpeed,
                useMotor,
                collideConnected);
            return;
        }
    }
    else if (Run_Room->m_pPhysicsWorld != NULL)
    {
        Error_Show_Action(
            "physics_joint_revolute_create: An instance does not have an associated physics representation",
            false);
        return;
    }
    Error_Show_Action("The current room does not have a physics world representation", false);
}

void F_PhysicsCreatePrismaticJoint(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;

    CInstance* pInstA = Object_GetInstance(YYGetInt32(arg, 0), selfinst, otherinst);
    if (pInstA == NULL)
    {
        char errstr[256] = { 0 };
        snprintf(errstr, sizeof(errstr), "Unable to find instance: %d", YYGetInt32(arg, 0));
        Error_Show_Action(errstr, false);
        return;
    }

    CInstance* pInstB = Object_GetInstance(YYGetInt32(arg, 1), selfinst, otherinst);
    if (pInstB == NULL)
    {
        char errstr[256] = { 0 };
        snprintf(errstr, sizeof(errstr), "Unable to find instance: %d", YYGetInt32(arg, 1));
        Error_Show_Action(errstr, false);
        return;
    }

    if (pInstA->m_pPhysicsObject != NULL && pInstB->m_pPhysicsObject != NULL)
    {
        if (Run_Room->m_pPhysicsWorld != NULL)
        {
            float xAnchor = YYGetFloat(arg, 2);
            float yAnchor = YYGetFloat(arg, 3);
            float xAxis = YYGetFloat(arg, 4);
            float yAxis = YYGetFloat(arg, 5);
            float lowerTrans = YYGetFloat(arg, 6);
            float upperTrans = YYGetFloat(arg, 7);
            bool useLimits = YYGetBool(arg, 8);
            float maxMotorForce = YYGetFloat(arg, 9);
            float maxSpeed = YYGetFloat(arg, 10);
            bool useMotor = YYGetBool(arg, 11);
            bool collideConnected = YYGetBool(arg, 12);
            Result.val = (double)Run_Room->m_pPhysicsWorld->CreatePrismaticJoint(
                pInstA->m_pPhysicsObject,
                pInstB->m_pPhysicsObject,
                xAnchor,
                yAnchor,
                xAxis,
                yAxis,
                lowerTrans,
                upperTrans,
                useLimits,
                maxMotorForce,
                maxSpeed,
                useMotor,
                collideConnected);
            return;
        }
    }
    else if (Run_Room->m_pPhysicsWorld != NULL)
    {
        Error_Show_Action(
            "physics_joint_prismatic_create: An instance does not have an associated physics representation",
            false);
        return;
    }
    Error_Show_Action("The current room does not have a physics world representation", false);
}

void F_PhysicsCreatePulleyJoint(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;

    CInstance* pInstA = Object_GetInstance(YYGetInt32(arg, 0), selfinst, otherinst);
    if (pInstA == NULL)
    {
        char errstr[256] = { 0 };
        snprintf(errstr, sizeof(errstr), "Unable to find instance: %d", YYGetInt32(arg, 0));
        Error_Show_Action(errstr, false);
        return;
    }

    CInstance* pInstB = Object_GetInstance(YYGetInt32(arg, 1), selfinst, otherinst);
    if (pInstB == NULL)
    {
        char errstr[256] = { 0 };
        snprintf(errstr, sizeof(errstr), "Unable to find instance: %d", YYGetInt32(arg, 1));
        Error_Show_Action(errstr, false);
        return;
    }

    if (pInstA->m_pPhysicsObject != NULL && pInstB->m_pPhysicsObject != NULL)
    {
        if (Run_Room->m_pPhysicsWorld != NULL)
        {
            float xGroundA = YYGetFloat(arg, 2);
            float yGroundA = YYGetFloat(arg, 3);
            float xGroundB = YYGetFloat(arg, 4);
            float yGroundB = YYGetFloat(arg, 5);
            float xLocalA = YYGetFloat(arg, 6);
            float yLocalA = YYGetFloat(arg, 7);
            float xLocalB = YYGetFloat(arg, 8);
            float yLocalB = YYGetFloat(arg, 9);
            float ratio = YYGetFloat(arg, 10);
            bool collideConnected = YYGetBool(arg, 11);
            Result.val = (double)Run_Room->m_pPhysicsWorld->CreatePulleyJoint(
                pInstA->m_pPhysicsObject,
                pInstB->m_pPhysicsObject,
                xGroundA, yGroundA,
                xGroundB, yGroundB,
                xLocalA, yLocalA,
                xLocalB, yLocalB,
                ratio, collideConnected);
            return;
        }
    }
    else if (Run_Room->m_pPhysicsWorld != NULL)
    {
        Error_Show_Action(
            "physics_joint_pulley_create: An instance does not have an associated physics representation",
            false);
        return;
    }
    Error_Show_Action("The current room does not have a physics world representation", false);
}

void F_PhysicsCreateWheelJoint(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;

    CInstance* pInstA = Object_GetInstance(YYGetInt32(arg, 0), selfinst, otherinst);
    if (pInstA == NULL)
    {
        char errstr[256] = { 0 };
        snprintf(errstr, sizeof(errstr), "Unable to find instance: %d", YYGetInt32(arg, 0));
        Error_Show_Action(errstr, false);
        return;
    }

    CInstance* pInstB = Object_GetInstance(YYGetInt32(arg, 1), selfinst, otherinst);
    if (pInstB == NULL)
    {
        char errstr[256] = { 0 };
        snprintf(errstr, sizeof(errstr), "Unable to find instance: %d", YYGetInt32(arg, 1));
        Error_Show_Action(errstr, false);
        return;
    }

    if (pInstA->m_pPhysicsObject != NULL && pInstB->m_pPhysicsObject != NULL)
    {
        if (Run_Room->m_pPhysicsWorld != NULL)
        {
            float xAnchor = YYGetFloat(arg, 2);
            float yAnchor = YYGetFloat(arg, 3);
            float xAxis = YYGetFloat(arg, 4);
            float yAxis = YYGetFloat(arg, 5);
            bool enableMotor = YYGetBool(arg, 6);
            float maxMotorTorque = YYGetFloat(arg, 7);
            float motorSpeed = YYGetFloat(arg, 8);
            float freqHz = YYGetFloat(arg, 9);
            float dampingRatio = YYGetFloat(arg, 10);
            bool collideConnected = YYGetBool(arg, 11);
            Result.val = (double)Run_Room->m_pPhysicsWorld->CreateWheelJoint(
                pInstA->m_pPhysicsObject,
                pInstB->m_pPhysicsObject,
                xAnchor, yAnchor,
                xAxis, yAxis,
                enableMotor,
                maxMotorTorque,
                motorSpeed,
                freqHz,
                dampingRatio,
                collideConnected);
            return;
        }
    }
    else if (Run_Room->m_pPhysicsWorld != NULL)
    {
        Error_Show_Action(
            "physics_joint_pulley_create: An instance does not have an associated physics representation",
            false);
        return;
    }
    Error_Show_Action("The current room does not have a physics world representation", false);
}

void F_PhysicsCreateGearJoint(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;

    CInstance* pInstA = Object_GetInstance(YYGetInt32(arg, 0), selfinst, otherinst);
    if (pInstA == NULL)
    {
        char errstr[256] = { 0 };
        snprintf(errstr, sizeof(errstr), "Unable to find instance: %d", YYGetInt32(arg, 0));
        Error_Show_Action(errstr, false);
        return;
    }

    CInstance* pInstB = Object_GetInstance(YYGetInt32(arg, 1), selfinst, otherinst);
    if (pInstB == NULL)
    {
        char errstr[256] = { 0 };
        snprintf(errstr, sizeof(errstr), "Unable to find instance: %d", YYGetInt32(arg, 1));
        Error_Show_Action(errstr, false);
        return;
    }

    if (pInstA->m_pPhysicsObject != NULL && pInstB->m_pPhysicsObject != NULL)
    {
        CPhysicsJoint* pJointA = CPhysicsJointFactory::FindJoint((unsigned int)YYGetInt32(arg, 2));
        CPhysicsJoint* pJointB = CPhysicsJointFactory::FindJoint((unsigned int)YYGetInt32(arg, 3));
        if (pJointA == NULL || pJointB == NULL)
        {
            Error_Show_Action("A joint does not exist", false);
            return;
        }

        if (Run_Room->m_pPhysicsWorld != NULL)
        {
            float ratio = YYGetFloat(arg, 4);
            Run_Room->m_pPhysicsWorld->CreateGearJoint(
                pInstA->m_pPhysicsObject,
                pInstB->m_pPhysicsObject,
                pJointA,
                pJointB,
                ratio);
            return;
        }
    }
    else if (Run_Room->m_pPhysicsWorld != NULL)
    {
        Error_Show_Action(
            "physics_joint_gear_create: An instance does not have an associated physics representation",
            false);
        return;
    }
    Error_Show_Action("The current room does not have a physics world representation", false);
}

void F_PhysicsCreateWeldJoint(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;

    CInstance* pInstA = Object_GetInstance(YYGetInt32(arg, 0), selfinst, otherinst);
    if (pInstA == NULL)
    {
        char errstr[256] = { 0 };
        snprintf(errstr, sizeof(errstr), "Unable to find instance: %d", YYGetInt32(arg, 0));
        Error_Show_Action(errstr, false);
        return;
    }

    CInstance* pInstB = Object_GetInstance(YYGetInt32(arg, 1), selfinst, otherinst);
    if (pInstB == NULL)
    {
        char errstr[256] = { 0 };
        snprintf(errstr, sizeof(errstr), "Unable to find instance: %d", YYGetInt32(arg, 1));
        Error_Show_Action(errstr, false);
        return;
    }

    if (pInstA->m_pPhysicsObject != NULL && pInstB->m_pPhysicsObject != NULL)
    {
        if (Run_Room->m_pPhysicsWorld != NULL)
        {
            float xAnchor = YYGetFloat(arg, 2);
            float yAnchor = YYGetFloat(arg, 3);
            float refAngle = YYGetFloat(arg, 4);
            float freqHz = YYGetFloat(arg, 5);
            float dampingRatio = YYGetFloat(arg, 6);
            bool collideConnected = YYGetBool(arg, 7);
            Result.val = (double)Run_Room->m_pPhysicsWorld->CreateWeldJoint(
                pInstA->m_pPhysicsObject,
                pInstB->m_pPhysicsObject,
                xAnchor, yAnchor,
                refAngle,
                freqHz,
                dampingRatio,
                collideConnected);
            return;
        }
    }
    else if (Run_Room->m_pPhysicsWorld != NULL)
    {
        Error_Show_Action(
            "physics_joint_pulley_create: An instance does not have an associated physics representation",
            false);
        return;
    }
    Error_Show_Action("The current room does not have a physics world representation", false);
}

void F_PhysicsCreateFrictionJoint(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;

    CInstance* pInstA = Object_GetInstance(YYGetInt32(arg, 0), selfinst, otherinst);
    if (pInstA == NULL)
    {
        char errstr[256] = { 0 };
        snprintf(errstr, sizeof(errstr), "Unable to find instance: %d", YYGetInt32(arg, 0));
        Error_Show_Action(errstr, false);
        return;
    }

    CInstance* pInstB = Object_GetInstance(YYGetInt32(arg, 1), selfinst, otherinst);
    if (pInstB == NULL)
    {
        char errstr[256] = { 0 };
        snprintf(errstr, sizeof(errstr), "Unable to find instance: %d", YYGetInt32(arg, 1));
        Error_Show_Action(errstr, false);
        return;
    }

    if (pInstA->m_pPhysicsObject != NULL && pInstB->m_pPhysicsObject != NULL)
    {
        if (Run_Room->m_pPhysicsWorld != NULL)
        {
            float xAnchor = YYGetFloat(arg, 2);
            float yAnchor = YYGetFloat(arg, 3);
            float maxForce = YYGetFloat(arg, 4);
            float maxTorque = YYGetFloat(arg, 5);
            bool collideConnected = YYGetBool(arg, 6);
            Result.val = (double)Run_Room->m_pPhysicsWorld->CreateFrictionJoint(
                pInstA->m_pPhysicsObject,
                pInstB->m_pPhysicsObject,
                xAnchor, yAnchor,
                maxForce,
                maxTorque,
                collideConnected);
            return;
        }
    }
    else if (Run_Room->m_pPhysicsWorld != NULL)
    {
        Error_Show_Action(
            "physics_joint_pulley_create: An instance does not have an associated physics representation",
            false);
        return;
    }
    Error_Show_Action("The current room does not have a physics world representation", false);
}

// ============================================================================
// Fixture/joint deletion, debug rendering & pause
// ============================================================================

void F_PhysicsDeleteFixture(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPhysicsFixtureFactory::DestroyFixture((unsigned int)YYGetInt32(arg, 0));
}

void F_PhysicsDeleteJoint(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    CPhysicsWorld* pWorld = Run_Room->m_pPhysicsWorld;
    if (pWorld != NULL)
    {
        pWorld->DeleteJoint(YYGetInt32(arg, 0));
    }
    else
    {
        Error_Show_Action("The current room does not have a physics world representation", false);
    }
}

void F_PhysicsDebugRender(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)otherinst; (void)argc; (void)arg;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        CPhysicsObject* pPhys = selfinst->m_pPhysicsObject;
        if (pPhys != NULL)
        {
            pPhys->DebugRender(1.0f / Run_Room->m_pPhysicsWorld->GetPixelToMetreScale());
        }
    }
    else
    {
        Error_Show_Action("The current room does not have a physics world representation", false);
    }
}

void F_PhysicsDebugRenderAll(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Run_Room->m_pPhysicsWorld->DebugRender(YYGetUint32(arg, 0));
    }
    else
    {
        Error_Show_Action("The current room does not have a physics world representation", false);
    }
}

void F_PhysicsPause(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        if (YYGetBool(arg, 0))
        {
            Run_Room->m_pPhysicsWorld->Pause();
        }
        else
        {
            Run_Room->m_pPhysicsWorld->Resume();
        }
    }
    else
    {
        Error_Show_Action(
            "physics_pause_enable() The current room does not have a physics world representation",
            false);
    }
}

// ============================================================================
// LiquidFun particle system functions
// ============================================================================

void F_PhysicsCreateParticle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        uint32 flags = YYGetUint32(arg, 0);
        float x = YYGetFloat(arg, 1);
        float y = YYGetFloat(arg, 2);
        float xspeed = YYGetFloat(arg, 3);
        float yspeed = YYGetFloat(arg, 4);
        TColor col = (TColor)YYGetInt32(arg, 5);
        float alpha = YYGetFloat(arg, 6);
        int category = YYGetInt32(arg, 7);
        Result.val = (double)Run_Room->m_pPhysicsWorld->CreateParticle(
            flags, x, y, xspeed, yspeed, col, alpha, category);
    }
    else
    {
        Error_Show_Action(
            "physics_particle_create() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsDestroyParticle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Run_Room->m_pPhysicsWorld->DeleteParticle(YYGetInt32(arg, 0));
    }
    else
    {
        Error_Show_Action(
            "physics_particle_delete() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsDestroyParticleRegionCircle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        float x = YYGetFloat(arg, 0);
        float y = YYGetFloat(arg, 1);
        float rad = YYGetFloat(arg, 2);
        Run_Room->m_pPhysicsWorld->DeleteParticleCircleRegion(x, y, rad);
    }
    else
    {
        Error_Show_Action(
            "physics_particle_delete_region_circle() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsDestroyParticleRegionBox(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        float x = YYGetFloat(arg, 0);
        float y = YYGetFloat(arg, 1);
        float halfW = YYGetFloat(arg, 2);
        float halfH = YYGetFloat(arg, 3);
        Run_Room->m_pPhysicsWorld->DeleteParticleBoxRegion(x, y, halfW, halfH);
    }
    else
    {
        Error_Show_Action(
            "physics_particle_delete_region_box() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsDestroyParticleRegionPoly(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        int listIdx = YYGetInt32(arg, 0);
        if (listIdx >= 0 && listIdx < listnumb && thelists.arr[listIdx] != NULL)
        {
            int count = thelists.arr[listIdx]->Size();
            if (count > 0)
            {
                float* points = (float*)MemoryManager::Alloc(count * (int)sizeof(float), __FILE__, __LINE__, true);
                int numPairs = count / 2;
                for (int i = 0; i < numPairs; ++i)
                {
                    points[i * 2]     = (float)thelists.arr[listIdx]->GetValue(i * 2)->val;
                    points[i * 2 + 1] = (float)thelists.arr[listIdx]->GetValue(i * 2 + 1)->val;
                }
                Run_Room->m_pPhysicsWorld->DeleteParticlePolyRegion(points, numPairs);
                MemoryManager::Free(points);
            }
        }
        else
        {
            Error_Show_Action("Data structure with index does not exist.", false);
        }
    }
    else
    {
        Error_Show_Action(
            "physics_particle_delete_region_poly() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsSetParticleFlags(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        int ind = YYGetInt32(arg, 0);
        uint32 flags = YYGetUint32(arg, 1);
        Run_Room->m_pPhysicsWorld->SetParticleFlags(ind, flags);
    }
    else
    {
        Error_Show_Action(
            "physics_particle_group_delete() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsSetParticleCategoryFlags(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        int category = YYGetInt32(arg, 0);
        uint32 flags = YYGetUint32(arg, 1);
        Run_Room->m_pPhysicsWorld->SetParticleCategoryFlags(category, flags);
    }
    else
    {
        Error_Show_Action(
            "physics_particle_group_delete() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsSetParticleGroupFlags(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        int groupIdx = YYGetInt32(arg, 0);
        uint32 flags = YYGetUint32(arg, 1);
        Run_Room->m_pPhysicsWorld->SetParticleGroupFlags(groupIdx, flags);
    }
    else
    {
        Error_Show_Action(
            "physics_particle_group_delete() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsGetParticleGroupFlags(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Result.val = (double)Run_Room->m_pPhysicsWorld->GetParticleGroupFlags(YYGetInt32(arg, 0));
    }
    else
    {
        Error_Show_Action(
            "physics_particle_create() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsBeginParticleGroup(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        uint32 typeflags = YYGetUint32(arg, 0);
        uint32 groupflags = YYGetUint32(arg, 1);
        float x = YYGetFloat(arg, 2);
        float y = YYGetFloat(arg, 3);
        float ang = YYGetFloat(arg, 4);
        float xspeed = YYGetFloat(arg, 5);
        float yspeed = YYGetFloat(arg, 6);
        float omega = YYGetFloat(arg, 7);
        TColor col = (TColor)YYGetInt32(arg, 8);
        float alpha = YYGetFloat(arg, 9);
        float strength = YYGetFloat(arg, 10);
        int category = YYGetInt32(arg, 11);
        Run_Room->m_pPhysicsWorld->BeginParticleGroup(
            typeflags, groupflags, x, y, ang, xspeed, yspeed, omega, col, alpha, strength, category);
    }
    else
    {
        Error_Show_Action(
            "physics_particle_group_begin() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleGroupSetCircle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Run_Room->m_pPhysicsWorld->ParticleGroupCircle(YYGetFloat(arg, 0));
    }
    else
    {
        Error_Show_Action(
            "physics_particle_group_circle() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleGroupSetBox(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        float halfW = YYGetFloat(arg, 0);
        float halfH = YYGetFloat(arg, 1);
        Run_Room->m_pPhysicsWorld->ParticleGroupBox(halfW, halfH);
    }
    else
    {
        Error_Show_Action(
            "physics_particle_group_box() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleGroupSetPoly(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Run_Room->m_pPhysicsWorld->ParticleGroupPoly();
    }
    else
    {
        Error_Show_Action(
            "physics_particle_group_polygon() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleGroupAddPoint(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        float x = YYGetFloat(arg, 0);
        float y = YYGetFloat(arg, 1);
        Run_Room->m_pPhysicsWorld->ParticleGroupAddPoint(x, y);
    }
    else
    {
        Error_Show_Action(
            "physics_particle_group_add_point() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsEndParticleGroup(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Result.val = (double)Run_Room->m_pPhysicsWorld->EndParticleGroup();
    }
    else
    {
        Error_Show_Action(
            "physics_particle_group_end() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsJoinParticleGroups(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        int groupTo = YYGetInt32(arg, 0);
        int groupFrom = YYGetInt32(arg, 1);
        Run_Room->m_pPhysicsWorld->JoinParticleGroups(groupTo, groupFrom);
    }
    else
    {
        Error_Show_Action(
            "physics_particle_group_join() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsDeleteParticleGroup(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Run_Room->m_pPhysicsWorld->DeleteParticleGroup(YYGetInt32(arg, 0));
    }
    else
    {
        Error_Show_Action(
            "physics_particle_group_delete() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsDrawParticles(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 2));
        if (pSpr != NULL)
        {
            uint32 typeMask = YYGetUint32(arg, 0);
            int category = YYGetInt32(arg, 1);
            int subimg = YYGetInt32(arg, 3);
            Run_Room->m_pPhysicsWorld->DrawParticles(typeMask, category, pSpr, subimg);
        }
    }
    else
    {
        Error_Show_Action(
            "physics_particles_draw() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsDrawParticlesExt(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        CSprite* pSpr = Sprite_Data(YYGetInt32(arg, 2));
        if (pSpr != NULL)
        {
            uint32 typeMask = YYGetUint32(arg, 0);
            int category = YYGetInt32(arg, 1);
            int subimg = YYGetInt32(arg, 3);
            float xsc = YYGetFloat(arg, 4);
            float ysc = YYGetFloat(arg, 5);
            float angDeg = YYGetFloat(arg, 6);
            TColor col = (TColor)YYGetInt32(arg, 7);
            float alpha = YYGetFloat(arg, 8);
            Run_Room->m_pPhysicsWorld->DrawParticlesExt(
                typeMask, category, pSpr, subimg, xsc, ysc, (angDeg * 3.1415927f) / 180.0f, col, alpha);
        }
    }
    else
    {
        Error_Show_Action(
            "physics_particles_draw() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleCount(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Result.val = (double)Run_Room->m_pPhysicsWorld->GetParticleCount();
    }
    else
    {
        Error_Show_Action(
            "physics_particle_count() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleData(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        IBuffer* pBuf = GetIBuffer(YYGetInt32(arg, 0));
        if (pBuf != NULL)
        {
            uint32 dataFlags = YYGetUint32(arg, 1);
            Run_Room->m_pPhysicsWorld->GetParticleData(pBuf, dataFlags);
        }
        else
        {
            Error_Show_Action("Illegal Buffer Index", false);
        }
    }
    else
    {
        Error_Show_Action(
            "physics_particle_data() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleDataParticle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        IBuffer* pBuf = GetIBuffer(YYGetInt32(arg, 1));
        if (pBuf != NULL)
        {
            int index = YYGetInt32(arg, 0);
            uint32 dataFlags = YYGetUint32(arg, 2);
            Run_Room->m_pPhysicsWorld->GetParticleDataParticle(index, pBuf, dataFlags);
        }
        else
        {
            Error_Show_Action("Illegal Buffer Index", false);
        }
    }
    else
    {
        Error_Show_Action(
            "physics_particle_get_data_particle() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleGroupCount(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Result.val = (double)Run_Room->m_pPhysicsWorld->GetParticleGroupCount(YYGetInt32(arg, 0));
    }
    else
    {
        Error_Show_Action(
            "physics_particle_group_count() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleDataGroup(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        IBuffer* pBuf = GetIBuffer(YYGetInt32(arg, 1));
        if (pBuf != NULL)
        {
            int groupIdx = YYGetInt32(arg, 0);
            uint32 dataFlags = YYGetUint32(arg, 2);
            Run_Room->m_pPhysicsWorld->GetParticleDataGroup(groupIdx, pBuf, dataFlags);
        }
        else
        {
            Error_Show_Action("Illegal Buffer Index", false);
        }
    }
    else
    {
        Error_Show_Action(
            "physics_particle_group_get_data() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleGroupMass(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Result.val = (double)Run_Room->m_pPhysicsWorld->GetParticleGroupMass(YYGetInt32(arg, 0));
    }
    else
    {
        Error_Show_Action(
            "physics_particle_group_get_mass() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleGroupInertia(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Result.val = (double)Run_Room->m_pPhysicsWorld->GetParticleGroupInertia(YYGetInt32(arg, 0));
    }
    else
    {
        Error_Show_Action(
            "physics_particle_group_get_inertia() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleGroupCentreX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Result.val = (double)Run_Room->m_pPhysicsWorld->GetParticleGroupCentreX(YYGetInt32(arg, 0));
    }
    else
    {
        Error_Show_Action(
            "physics_particle_group_get_centre_x() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleGroupCentreY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Result.val = (double)Run_Room->m_pPhysicsWorld->GetParticleGroupCentreY(YYGetInt32(arg, 0));
    }
    else
    {
        Error_Show_Action(
            "physics_particle_group_get_centre_y() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleGroupVelX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Result.val = (double)Run_Room->m_pPhysicsWorld->GetParticleGroupVelocityX(YYGetInt32(arg, 0));
    }
    else
    {
        Error_Show_Action(
            "physics_particle_group_get_vel_x() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleGroupVelY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Result.val = (double)Run_Room->m_pPhysicsWorld->GetParticleGroupVelocityY(YYGetInt32(arg, 0));
    }
    else
    {
        Error_Show_Action(
            "physics_particle_group_get_vel_y() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleGroupAngVel(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Result.val = (double)Run_Room->m_pPhysicsWorld->GetParticleGroupOmega(YYGetInt32(arg, 0));
    }
    else
    {
        Error_Show_Action(
            "physics_particle_group_get_x() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleGroupX(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Result.val = (double)Run_Room->m_pPhysicsWorld->GetParticleGroupX(YYGetInt32(arg, 0));
    }
    else
    {
        Error_Show_Action(
            "physics_particle_group_get_x() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleGroupY(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Result.val = (double)Run_Room->m_pPhysicsWorld->GetParticleGroupY(YYGetInt32(arg, 0));
    }
    else
    {
        Error_Show_Action(
            "physics_particle_group_get_y() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleGroupAngle(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Result.val = (double)Run_Room->m_pPhysicsWorld->GetParticleGroupAngle(YYGetInt32(arg, 0));
    }
    else
    {
        Error_Show_Action(
            "physics_particle_group_get_angle() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleMaxCount(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Result.val = (double)Run_Room->m_pPhysicsWorld->GetParticleMaxCount();
    }
    else
    {
        Error_Show_Action(
            "physics_particle_max_count() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleRadius(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Result.val = (double)Run_Room->m_pPhysicsWorld->GetParticleRadius();
    }
    else
    {
        Error_Show_Action(
            "physics_particle_radius() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleDensity(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Result.val = (double)Run_Room->m_pPhysicsWorld->GetParticleDensity();
    }
    else
    {
        Error_Show_Action(
            "physics_particle_density() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleDamping(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Result.val = (double)Run_Room->m_pPhysicsWorld->GetParticleDamping();
    }
    else
    {
        Error_Show_Action(
            "physics_particle_damping() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleGravityScale(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)selfinst; (void)otherinst; (void)argc; (void)arg;
    Result.kind = VALUE_REAL;
    Result.val = -1.0;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Result.val = (double)Run_Room->m_pPhysicsWorld->GetParticleGravityScale();
    }
    else
    {
        Error_Show_Action(
            "physics_particle_gravity_scale() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleSetMaxCount(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Run_Room->m_pPhysicsWorld->SetParticleMaxCount(YYGetInt32(arg, 0));
    }
    else
    {
        Error_Show_Action(
            "physics_particle_set_max_count() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleSetRadius(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Run_Room->m_pPhysicsWorld->SetParticleRadius(YYGetFloat(arg, 0));
    }
    else
    {
        Error_Show_Action(
            "physics_particle_set_radius() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleSetDensity(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Run_Room->m_pPhysicsWorld->SetParticleDensity(YYGetFloat(arg, 0));
    }
    else
    {
        Error_Show_Action(
            "physics_particle_set_radius() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleSetDamping(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Run_Room->m_pPhysicsWorld->SetParticleDamping(YYGetFloat(arg, 0));
    }
    else
    {
        Error_Show_Action(
            "physics_particle_set_damping() The current room does not have a physics world representation",
            false);
    }
}

void F_PhysicsParticleSetGravityScale(RValue& Result, CInstance* selfinst, CInstance* otherinst, int argc, RValue* arg)
{
    (void)Result; (void)selfinst; (void)otherinst; (void)argc;
    if (Run_Room != NULL && Run_Room->m_pPhysicsWorld != NULL)
    {
        Run_Room->m_pPhysicsWorld->SetParticleGravityScale(YYGetFloat(arg, 0));
    }
    else
    {
        Error_Show_Action(
            "physics_particle_set_gravity_scale() The current room does not have a physics world representation",
            false);
    }
}

// ============================================================================
// Function table registration (0x007141d0, C linkage)
// ============================================================================

extern "C" void InitPhysicsFunctions()
{
    Function_Add("physics_world_create", F_PhysicsCreateWorld, 1, true);
    Function_Add("physics_world_gravity", F_PhysicsSetGravity, 2, true);
    Function_Add("physics_world_update_speed", F_PhysicsSetUpdateSpeed, 1, true);
    Function_Add("physics_world_update_iterations", F_PhysicsSetUpdateIterations, 1, true);
    Function_Add("physics_world_draw_debug", F_PhysicsDebugRenderAll, 1, true);
    Function_Add("physics_pause_enable", F_PhysicsPause, 1, true);
    Function_Add("physics_fixture_create", F_PhysicsCreateFixture, 0, true);
    Function_Add("physics_fixture_set_kinematic", F_PhysicsFixtureSetKinematic, 1, true);
    Function_Add("physics_fixture_set_awake", F_PhysicsFixtureSetAwake, 2, true);
    Function_Add("physics_fixture_set_density", F_PhysicsFixtureSetDensity, 2, true);
    Function_Add("physics_fixture_set_restitution", F_PhysicsFixtureSetRestitution, 2, true);
    Function_Add("physics_fixture_set_friction", F_PhysicsFixtureSetFriction, 2, true);
    Function_Add("physics_fixture_set_collision_group", F_PhysicsFixtureSetCollisionGroup, 2, true);
    Function_Add("physics_fixture_set_sensor", F_PhysicsFixtureSetSensor, 2, true);
    Function_Add("physics_fixture_set_linear_damping", F_PhysicsFixtureLinearDamping, 2, true);
    Function_Add("physics_fixture_set_angular_damping", F_PhysicsFixtureAngularDamping, 2, true);
    Function_Add("physics_fixture_set_circle_shape", F_PhysicsFixtureSetCircleShape, 2, true);
    Function_Add("physics_fixture_set_box_shape", F_PhysicsFixtureSetBoxShape, 3, true);
    Function_Add("physics_fixture_set_edge_shape", F_PhysicsFixtureSetEdgeShape, 5, true);
    Function_Add("physics_fixture_set_polygon_shape", F_PhysicsFixtureSetPolygonShape, 1, true);
    Function_Add("physics_fixture_set_chain_shape", F_PhysicsFixtureSetChainShape, 2, true);
    Function_Add("physics_fixture_add_point", F_PhysicsFixtureAddShapePoint, 3, true);
    Function_Add("physics_fixture_bind", F_PhysicsBindFixture, 2, true);
    Function_Add("physics_fixture_bind_ext", F_PhysicsBindFixtureExt, 4, true);
    Function_Add("physics_fixture_delete", F_PhysicsDeleteFixture, 1, true);
    Function_Add("physics_apply_force", F_PhysicsApplyForce, 4, true);
    Function_Add("physics_apply_impulse", F_PhysicsApplyImpulse, 4, true);
    Function_Add("physics_apply_angular_impulse", F_PhysicsApplyAngularImpulse, 1, true);
    Function_Add("physics_apply_local_force", F_PhysicsApplyLocalForce, 4, true);
    Function_Add("physics_apply_local_impulse", F_PhysicsApplyLocalImpulse, 4, true);
    Function_Add("physics_apply_torque", F_PhysicsApplyTorque, 1, true);
    Function_Add("physics_mass_properties", F_PhysicsSetMass, 4, true);
    Function_Add("physics_draw_debug", F_PhysicsDebugRender, 0, true);
    Function_Add("physics_test_overlap", F_PhysicsTestOverlap, 4, true);
    Function_Add("physics_remove_fixture", F_PhysicsRemoveFixture, 2, true);
    Function_Add("physics_get_friction", F_PhysicsGetFriction, 1, true);
    Function_Add("physics_get_density", F_PhysicsGetDensity, 1, true);
    Function_Add("physics_get_restitution", F_PhysicsGetRestitution, 1, true);
    Function_Add("physics_set_friction", F_PhysicsSetFriction, 2, true);
    Function_Add("physics_set_density", F_PhysicsSetDensity, 2, true);
    Function_Add("physics_set_restitution", F_PhysicsSetRestitution, 2, true);
    Function_Add("physics_joint_distance_create", F_PhysicsCreateDistanceJoint, 7, true);
    Function_Add("physics_joint_rope_create", F_PhysicsCreateRopeJoint, 8, true);
    Function_Add("physics_joint_revolute_create", F_PhysicsCreateRevoluteJoint, 11, true);
    Function_Add("physics_joint_prismatic_create", F_PhysicsCreatePrismaticJoint, 13, true);
    Function_Add("physics_joint_pulley_create", F_PhysicsCreatePulleyJoint, 12, true);
    Function_Add("physics_joint_wheel_create", F_PhysicsCreateWheelJoint, 12, true);
    Function_Add("physics_joint_gear_create", F_PhysicsCreateGearJoint, 5, true);
    Function_Add("physics_joint_weld_create", F_PhysicsCreateWeldJoint, 8, true);
    Function_Add("physics_joint_friction_create", F_PhysicsCreateFrictionJoint, 7, false);
    Function_Add("physics_joint_enable_motor", F_PhysicsJointEnableMotor, 2, true);
    Function_Add("physics_joint_get_value", F_PhysicsJointGetValue, 2, true);
    Function_Add("physics_joint_set_value", F_PhysicsJointSetValue, 3, true);
    Function_Add("physics_joint_delete", F_PhysicsDeleteJoint, 1, true);
    Function_Add("physics_particle_create", F_PhysicsCreateParticle, 8, true);
    Function_Add("physics_particle_delete", F_PhysicsDestroyParticle, 1, true);
    Function_Add("physics_particle_delete_region_circle", F_PhysicsDestroyParticleRegionCircle, 3, false);
    Function_Add("physics_particle_delete_region_box", F_PhysicsDestroyParticleRegionBox, 4, false);
    Function_Add("physics_particle_delete_region_poly", F_PhysicsDestroyParticleRegionPoly, 1, false);
    Function_Add("physics_particle_set_flags", F_PhysicsSetParticleFlags, 2, false);
    Function_Add("physics_particle_set_category_flags", F_PhysicsSetParticleCategoryFlags, 2, false);
    Function_Add("physics_particle_draw", F_PhysicsDrawParticles, 4, true);
    Function_Add("physics_particle_draw_ext", F_PhysicsDrawParticlesExt, 9, true);
    Function_Add("physics_particle_count", F_PhysicsParticleCount, 0, true);
    Function_Add("physics_particle_get_data", F_PhysicsParticleData, 2, true);
    Function_Add("physics_particle_get_data_particle", F_PhysicsParticleDataParticle, 2, true);
    Function_Add("physics_particle_group_begin", F_PhysicsBeginParticleGroup, 12, true);
    Function_Add("physics_particle_group_circle", F_PhysicsParticleGroupSetCircle, 2, true);
    Function_Add("physics_particle_group_box", F_PhysicsParticleGroupSetBox, 3, true);
    Function_Add("physics_particle_group_polygon", F_PhysicsParticleGroupSetPoly, 1, true);
    Function_Add("physics_particle_group_add_point", F_PhysicsParticleGroupAddPoint, 3, true);
    Function_Add("physics_particle_group_end", F_PhysicsEndParticleGroup, 0, true);
    Function_Add("physics_particle_group_join", F_PhysicsJoinParticleGroups, 2, true);
    Function_Add("physics_particle_group_delete", F_PhysicsDeleteParticleGroup, 1, true);
    Function_Add("physics_particle_group_count", F_PhysicsParticleGroupCount, 1, true);
    Function_Add("physics_particle_group_get_data", F_PhysicsParticleDataGroup, 3, true);
    Function_Add("physics_particle_group_get_mass", F_PhysicsParticleGroupMass, 1, false);
    Function_Add("physics_particle_group_get_inertia", F_PhysicsParticleGroupInertia, 1, false);
    Function_Add("physics_particle_group_get_centre_x", F_PhysicsParticleGroupCentreX, 1, false);
    Function_Add("physics_particle_group_get_centre_y", F_PhysicsParticleGroupCentreY, 1, false);
    Function_Add("physics_particle_group_get_vel_x", F_PhysicsParticleGroupVelX, 1, false);
    Function_Add("physics_particle_group_get_vel_y", F_PhysicsParticleGroupVelY, 1, false);
    Function_Add("physics_particle_group_get_ang_vel", F_PhysicsParticleGroupAngVel, 1, false);
    Function_Add("physics_particle_group_get_x", F_PhysicsParticleGroupX, 1, false);
    Function_Add("physics_particle_group_get_y", F_PhysicsParticleGroupY, 1, false);
    Function_Add("physics_particle_group_get_angle", F_PhysicsParticleGroupAngle, 1, false);
    Function_Add("physics_particle_set_group_flags", F_PhysicsSetParticleGroupFlags, 2, false);
    Function_Add("physics_particle_get_group_flags", F_PhysicsGetParticleGroupFlags, 1, false);
    Function_Add("physics_particle_get_max_count", F_PhysicsParticleMaxCount, 0, false);
    Function_Add("physics_particle_get_radius", F_PhysicsParticleRadius, 0, false);
    Function_Add("physics_particle_get_density", F_PhysicsParticleDensity, 0, false);
    Function_Add("physics_particle_get_damping", F_PhysicsParticleDamping, 0, false);
    Function_Add("physics_particle_get_gravity_scale", F_PhysicsParticleGravityScale, 0, false);
    Function_Add("physics_particle_set_max_count", F_PhysicsParticleSetMaxCount, 1, false);
    Function_Add("physics_particle_set_radius", F_PhysicsParticleSetRadius, 1, false);
    Function_Add("physics_particle_set_density", F_PhysicsParticleSetDensity, 1, false);
    Function_Add("physics_particle_set_damping", F_PhysicsParticleSetDamping, 1, false);
    Function_Add("physics_particle_set_gravity_scale", F_PhysicsParticleSetGravityScale, 1, false);
}
