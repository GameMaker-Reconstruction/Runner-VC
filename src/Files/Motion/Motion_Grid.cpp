// ============================================================================
// Files/Motion/Motion_Grid.cpp
// Motion planning grid registry (`mp_grid_*`) lifecycle, obstacle editing,
// pathfinding, debug visualization, and DS grid export.
// ============================================================================

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/LLVM/Ref.h"
#include "Files/LLVM/YYGML.h"
#include "Files/Code/Code_Error.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Path/Path_Class.h"
#include "Files/Support/Support_Data_Structures.h"
#include "Files/Motion/Motion_Grid.h"

// External DS grid table accessor (defined in Files/Function/Function_D3D/DS)
extern CDS_Grid** GetTheGrids(int& _numb);

// ============================================================================
// File-Scope Globals (Files/Motion/Motion_Grid.cpp:45-61)
// ============================================================================

int     g_path_currsize    = -1;
int     g_path_head        = 0;
int     g_path_tail        = 0;
int     g_path_queue_count = 0;
int*    g_pPathBuff        = NULL;

CGrid** gridstruct         = NULL;
int     gridcount          = 0;

// ============================================================================
// Motion_Grid_Create (0x005959a0)
// ============================================================================

int Motion_Grid_Create(int left, int top, int hcells, int vcells, int cellw, int cellh)
{
    int idx = 0;
    if ((gridcount > 0) && (gridstruct != NULL))
    {
        for (; idx < gridcount; ++idx)
        {
            if (gridstruct[idx] == NULL)
                break;
        }
    }

    if (idx == gridcount)
    {
        MemoryManager::SetLength((void**)&gridstruct, (size_t)((gridcount + 1) * (int)sizeof(CGrid*)), __FILE__, __LINE__);
        ++gridcount;
    }

    gridstruct[idx] = new CGrid(left, top, hcells, vcells, cellw, cellh);
    return idx;
}

// ============================================================================
// Motion_Grid_Destroy (0x00595ae0)
// ============================================================================

void Motion_Grid_Destroy(int id)
{
    if ((id >= 0) && (id < gridcount))
    {
        if (gridstruct[id] != NULL)
        {
            delete gridstruct[id];
            gridstruct[id] = NULL;
        }
    }
}

// ============================================================================
// Motion_Grid_ClearAll (0x00595b20)
// ============================================================================

void Motion_Grid_ClearAll(int id)
{
    if ((id >= 0) && (id < gridcount))
    {
        if (gridstruct[id] != NULL)
        {
            gridstruct[id]->ClearAll();
        }
    }
}

// ============================================================================
// Motion_Grid_ClearCell (0x00595b90)
// ============================================================================

void Motion_Grid_ClearCell(int id, int i, int j)
{
    if ((id >= 0) && (id < gridcount))
    {
        if (gridstruct[id] != NULL)
        {
            gridstruct[id]->ClearCell(i, j);
        }
    }
}

// ============================================================================
// Motion_Grid_ClearRectangle (0x00595be0)
// ============================================================================

void Motion_Grid_ClearRectangle(int id, int x1, int y1, int x2, int y2)
{
    if ((id >= 0) && (id < gridcount))
    {
        if (gridstruct[id] != NULL)
        {
            gridstruct[id]->ClearRectangle(x1, y1, x2, y2);
        }
    }
}

// ============================================================================
// Motion_Grid_AddCell (0x00595d00)
// ============================================================================

void Motion_Grid_AddCell(int id, int x, int y)
{
    if ((id >= 0) && (id < gridcount))
    {
        if (gridstruct[id] != NULL)
        {
            gridstruct[id]->AddCell(x, y);
        }
    }
}

// ============================================================================
// Motion_Grid_GetCell (0x00595d50)
// ============================================================================

int Motion_Grid_GetCell(int id, int x, int y)
{
    if ((id >= 0) && (id < gridcount))
    {
        if (gridstruct[id] != NULL)
        {
            return gridstruct[id]->GetCell(x, y);
        }
    }
    return -1;
}

// ============================================================================
// Motion_Grid_AddRectangle (0x00595da0)
// ============================================================================

void Motion_Grid_AddRectangle(int id, int x1, int y1, int x2, int y2)
{
    if ((id >= 0) && (id < gridcount))
    {
        if (gridstruct[id] != NULL)
        {
            gridstruct[id]->AddRectangle(x1, y1, x2, y2);
        }
    }
}

// ============================================================================
// Motion_Grid_AddInstance (0x00595ec0)
// ============================================================================

void Motion_Grid_AddInstance(int id, CInstance* inst, bool prec)
{
    if ((id >= 0) && (id < gridcount))
    {
        if (gridstruct[id] != NULL)
        {
            gridstruct[id]->AddInstance(inst, prec);
        }
    }
}

// ============================================================================
// Motion_Grid_Path (0x00595f00)
// ============================================================================

bool Motion_Grid_Path(int id, CPath* path, int xs, int ys, int xg, int yg, bool allowdiag)
{
    if ((id >= 0) && (id < gridcount))
    {
        if (gridstruct[id] != NULL)
        {
            return gridstruct[id]->FindPath(path, xs, ys, xg, yg, allowdiag);
        }
    }
    return false;
}

// ============================================================================
// Motion_Grid_Draw (0x00595f70)
// ============================================================================

void Motion_Grid_Draw(int id)
{
    if ((id >= 0) && (id < gridcount))
    {
        if (gridstruct[id] != NULL)
        {
            gridstruct[id]->Draw();
        }
    }
}

// ============================================================================
// Motion_Grid_to_dsGrid (0x005960a0)
// ============================================================================

void Motion_Grid_to_dsGrid(int _src, int _dest)
{
    int numb = 0;
    CDS_Grid** pGrids = GetTheGrids(numb);

    if ((_src < 0) || (_dest < 0) || (_src >= gridcount) || (_dest >= numb) ||
        (gridstruct[_src] == NULL) || (pGrids[_dest] == NULL))
    {
        Error_Show_Action("Invalid source or destination grid", false);
        return;
    }

    CGrid*    pSrc  = gridstruct[_src];
    CDS_Grid* pDest = pGrids[_dest];

    if ((pSrc->i_hcells != pDest->i_w) || (pSrc->i_vcells != pDest->i_h))
    {
        Error_Show_Action("Error, grid sizes do not match (mp_grid_to_ds_grid) ", false);
        return;
    }

    RValue val;
    val.kind  = VALUE_REAL;
    val.flags = 0;

    for (int y = 0; y < pSrc->i_vcells; ++y)
    {
        for (int x = 0; x < pSrc->i_hcells; ++x)
        {
            val.val = (double)pSrc->GetCell(x, y);
            pDest->Set(x, y, &val);
        }
    }
}

// ============================================================================
// FINALIZE_Motion_Grid (0x005961c0)
// ============================================================================

void FINALIZE_Motion_Grid()
{
    if (gridstruct != NULL)
    {
        for (int i = 0; i < gridcount; ++i)
        {
            if (gridstruct[i] != NULL)
            {
                delete gridstruct[i];
                gridstruct[i] = NULL;
            }
        }
        MemoryManager::Free(gridstruct);
        gridstruct = NULL;
        gridcount  = 0;
    }
}
