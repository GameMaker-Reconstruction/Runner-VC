#ifndef __MOTION_GRID_H__
#define __MOTION_GRID_H__

// ============================================================================
// Files/Motion/Motion_Grid.h
// Motion planning occupancy grid (`CGrid`, sizeof == 36), circular BFS queue,
// and `Motion_Grid_*` subsystem entry points.
// ============================================================================

#include <stddef.h>
#include <string.h>

#include "Platform/common.h"
#include "Platform/MemoryManager.h"
#include "Files/Instance/Instance_Class.h"
#include "Files/Path/Path_Class.h"
#include "Files/Graphics/Graphics_Draw.h"

typedef unsigned int TColor;

// Global circular BFS queue storage (defined in Files/Motion/Motion_Grid.cpp)
extern int  g_path_currsize;
extern int  g_path_head;
extern int  g_path_tail;
extern int  g_path_queue_count;
extern int* g_pPathBuff;

// ============================================================================
// CGrid (Files/Motion/Motion_Grid.h:34, sizeof == 36 on i386)
// ============================================================================

class CGrid
{
public:
    /* +0x0000 */ // vptr$CGrid
    /* +0x0004 */ int  i_left;
    /* +0x0008 */ int  i_top;
    /* +0x000c */ int  i_cellw;
    /* +0x0010 */ int  i_cellh;
    /* +0x0014 */ int  i_hcells;
    /* +0x0018 */ int  i_vcells;
    /* +0x001c */ int* i_cells;
    /* +0x0020 */ int  i_cells_length;

    CGrid(int left, int top, int hcells, int vcells, int cellw, int cellh)
    {
        i_left         = left;
        i_top          = top;
        i_hcells       = hcells;
        i_vcells       = vcells;
        i_cellw        = cellw;
        i_cellh        = cellh;
        i_cells        = NULL;
        i_cells_length = hcells * vcells;
        MemoryManager::SetLength((void**)&i_cells, (size_t)(hcells * vcells * (int)sizeof(int)), __FILE__, __LINE__);
        ClearAll();
    }

    void ClearAll()
    {
        for (int i = 0; i < i_hcells; ++i)
        {
            for (int j = 0; j < i_vcells; ++j)
            {
                i_cells[i * i_vcells + j] = 0;
            }
        }
    }

    void ClearCell(int i, int j)
    {
        if ((i >= 0) && (i < i_hcells) && (j >= 0) && (j < i_vcells))
        {
            i_cells[i * i_vcells + j] = 0;
        }
    }

    void ClearRectangle(int x1, int y1, int x2, int y2)
    {
        int xlo = (x1 <= x2) ? x1 : x2;
        int xhi = (x1 >= x2) ? x1 : x2;
        int ylo = (y1 <= y2) ? y1 : y2;
        int yhi = (y1 >= y2) ? y1 : y2;

        int minx = (xlo - i_left) / i_cellw;
        if (minx < 0)
            minx = 0;
        int maxx = (xhi - i_left) / i_cellw;
        if (maxx >= i_hcells)
            maxx = i_hcells - 1;

        int miny = (ylo - i_top) / i_cellh;
        if (miny < 0)
            miny = 0;
        int maxy = (yhi - i_top) / i_cellh;
        if (maxy >= i_vcells)
            maxy = i_vcells - 1;

        for (int i = minx; i <= maxx; ++i)
        {
            for (int j = miny; j <= maxy; ++j)
            {
                i_cells[i * i_vcells + j] = 0;
            }
        }
    }

    void AddCell(int i, int j)
    {
        if ((i >= 0) && (i < i_hcells) && (j >= 0) && (j < i_vcells))
        {
            i_cells[i * i_vcells + j] = -1;
        }
    }

    int GetCell(int i, int j)
    {
        if ((i >= 0) && (i < i_hcells) && (j >= 0) && (j < i_vcells))
        {
            return i_cells[i * i_vcells + j];
        }
        return -1;
    }

    void AddRectangle(int x1, int y1, int x2, int y2)
    {
        int xlo = (x1 <= x2) ? x1 : x2;
        int xhi = (x1 >= x2) ? x1 : x2;
        int ylo = (y1 <= y2) ? y1 : y2;
        int yhi = (y1 >= y2) ? y1 : y2;

        int minx = (xlo - i_left) / i_cellw;
        if (minx < 0)
            minx = 0;
        int maxx = (xhi - i_left) / i_cellw;
        if (maxx >= i_hcells)
            maxx = i_hcells - 1;

        int miny = (ylo - i_top) / i_cellh;
        if (miny < 0)
            miny = 0;
        int maxy = (yhi - i_top) / i_cellh;
        if (maxy >= i_vcells)
            maxy = i_vcells - 1;

        for (int i = minx; i <= maxx; ++i)
        {
            for (int j = miny; j <= maxy; ++j)
            {
                i_cells[i * i_vcells + j] = -1;
            }
        }
    }

    void AddInstance(CInstance* inst, bool prec)
    {
        if (inst == NULL)
            return;

        int minx = (inst->GetBBox()->left - i_left) / i_cellw;
        if (minx < 0)
            minx = 0;
        int maxx = (inst->GetBBox()->right - i_left) / i_cellw;
        if (maxx >= i_hcells)
            maxx = i_hcells - 1;

        int miny = (inst->GetBBox()->top - i_top) / i_cellh;
        if (miny < 0)
            miny = 0;
        int maxy = (inst->GetBBox()->bottom - i_top) / i_cellh;
        if (maxy >= i_vcells)
            maxy = i_vcells - 1;

        for (int i = minx; i <= maxx; ++i)
        {
            for (int j = miny; j <= maxy; ++j)
            {
                if (prec)
                {
                    if (i_cells[i * i_vcells + j] >= 0)
                    {
                        float x1 = (float)(i_left + i * i_cellw);
                        float y1 = (float)(i_top  + j * i_cellh);
                        float x2 = (float)(i_left + (i + 1) * i_cellw) - 1.0f;
                        float y2 = (float)(i_top  + (j + 1) * i_cellh) - 1.0f;
                        if (inst->Collision_Rectangle(x1, y1, x2, y2, true))
                        {
                            i_cells[i * i_vcells + j] = -1;
                        }
                    }
                }
                else
                {
                    i_cells[i * i_vcells + j] = -1;
                }
            }
        }
    }

    void ReallocQueue()
    {
        int newSize = (g_path_currsize < 0) ? 4096 : (2 * g_path_currsize);
        int* pNew = (int*)MemoryManager::Alloc((size_t)(newSize * (int)sizeof(int)), __FILE__, __LINE__, true);

        if (g_path_currsize > 0)
        {
            if (g_path_head <= g_path_tail)
            {
                int tailCount = g_path_currsize - g_path_tail;
                memcpy(pNew, &g_pPathBuff[g_path_tail], (size_t)(tailCount * (int)sizeof(int)));
                memcpy(&pNew[tailCount], g_pPathBuff, (size_t)(g_path_head * (int)sizeof(int)));
                g_path_head += tailCount;
                g_path_tail = 0;
            }
            else
            {
                memcpy(pNew, &g_pPathBuff[g_path_tail], (size_t)((g_path_head - g_path_tail) * (int)sizeof(int)));
                g_path_head -= g_path_tail;
                g_path_tail = 0;
                MemoryManager::Free(g_pPathBuff);
            }
        }

        g_pPathBuff     = pNew;
        g_path_currsize = newSize;
    }

    void path_enqueue(int _val)
    {
        if (((g_path_head + 1) & (g_path_currsize - 1)) == g_path_tail)
        {
            ReallocQueue();
        }
        g_pPathBuff[g_path_head] = _val;
        g_path_head = (g_path_head + 1) & (g_path_currsize - 1);
        ++g_path_queue_count;
    }

    int path_dequeue()
    {
        int val = g_pPathBuff[g_path_tail];
        g_path_tail = (g_path_tail + 1) & (g_path_currsize - 1);
        --g_path_queue_count;
        return val;
    }

    void path_queue_Init()
    {
        if (g_path_currsize == 0)
        {
            ReallocQueue();
        }
        g_path_head        = 0;
        g_path_tail        = 0;
        g_path_queue_count = 0;
    }

    bool FindPath(CPath* path, int xs, int ys, int xg, int yg, bool allowdiag)
    {
        if (path == NULL)
            return false;

        path_queue_Init();

        if ((xs < i_left) || (xs >= i_left + i_hcells * i_cellw))
            return false;
        if ((ys < i_top) || (ys >= i_top + i_vcells * i_cellh))
            return false;

        int xsc = (xs - i_left) / i_cellw;
        int ysc = (ys - i_top)  / i_cellh;
        if (i_cells[xsc * i_vcells + ysc] < 0)
            return false;

        if ((xg < i_left) || (xg >= i_left + i_hcells * i_cellw))
            return false;
        if ((yg < i_top) || (yg >= i_top + i_vcells * i_cellh))
            return false;

        int xgc = (xg - i_left) / i_cellw;
        int ygc = (yg - i_top)  / i_cellh;
        if (i_cells[xgc * i_vcells + ygc] < 0)
            return false;

        i_cells[xsc * i_vcells + ysc] = 1;
        path_enqueue(xsc * i_vcells + ysc);

        bool found = false;

        while (g_path_queue_count != 0)
        {
            int cell = path_dequeue();
            int cx   = cell / i_vcells;
            int cy   = cell % i_vcells;

            if ((cx == xgc) && (cy == ygc))
            {
                path->Clear();
                path->SetKind(P_STRAIGHT);
                path->SetClosed(false);
                path->AddPoint((float)xg, (float)yg, 100.0f);

                while (!((xgc == xsc) && (ygc == ysc)))
                {
                    int curVal  = i_cells[xgc * i_vcells + ygc];
                    int prevVal = curVal - 1;

                    bool b_l  = (xgc > 0)            && (i_cells[(xgc - 1) * i_vcells + ygc] == prevVal);
                    bool b_r  = (xgc < i_hcells - 1) && (i_cells[(xgc + 1) * i_vcells + ygc] == prevVal);
                    bool b_u  = (ygc > 0)            && (i_cells[xgc * i_vcells + (ygc - 1)] == prevVal);
                    bool b_d  = (ygc < i_vcells - 1) && (i_cells[xgc * i_vcells + (ygc + 1)] == prevVal);
                    bool b_ld = (xgc > 0)            && (ygc < i_vcells - 1) && (i_cells[(xgc - 1) * i_vcells + (ygc + 1)] == prevVal);
                    bool b_rd = (xgc < i_hcells - 1) && (ygc < i_vcells - 1) && (i_cells[(xgc + 1) * i_vcells + (ygc + 1)] == prevVal);
                    bool b_lu = (xgc > 0)            && (ygc > 0)            && (i_cells[(xgc - 1) * i_vcells + (ygc - 1)] == prevVal);
                    bool b_ru = (xgc < i_hcells - 1) && (ygc > 0)            && (i_cells[(xgc + 1) * i_vcells + (ygc - 1)] == prevVal);

                    if (b_l)
                    {
                        --xgc;
                    }
                    else if (b_r)
                    {
                        ++xgc;
                    }
                    else if (b_u)
                    {
                        --ygc;
                    }
                    else if (b_d)
                    {
                        ++ygc;
                    }
                    else if (allowdiag && b_ld)
                    {
                        --xgc;
                        ++ygc;
                    }
                    else if (allowdiag && b_rd)
                    {
                        ++xgc;
                        ++ygc;
                    }
                    else if (allowdiag && b_lu)
                    {
                        --xgc;
                        --ygc;
                    }
                    else if (allowdiag && b_ru)
                    {
                        ++xgc;
                        --ygc;
                    }

                    if ((xgc == xsc) && (ygc == ysc))
                        break;

                    path->AddPoint(
                        (float)(i_left + xgc * i_cellw) + (float)(i_cellw / 2),
                        (float)(i_top  + ygc * i_cellh) + (float)(i_cellh / 2),
                        100.0f);
                }

                path->AddPoint((float)xs, (float)ys, 100.0f);
                path->Reverse();
                found = true;
                break;
            }

            int nextVal = i_cells[cell] + 1;

            bool ok_ld = (cx > 0)            && (cy < i_vcells - 1) && (i_cells[(cx - 1) * i_vcells + (cy + 1)] == 0);
            bool ok_d  = (cy < i_vcells - 1) && (i_cells[cx * i_vcells + (cy + 1)] == 0);
            bool ok_rd = (cx < i_hcells - 1) && (cy < i_vcells - 1) && (i_cells[(cx + 1) * i_vcells + (cy + 1)] == 0);
            bool ok_l  = (cx > 0)            && (i_cells[(cx - 1) * i_vcells + cy] == 0);
            bool ok_r  = (cx < i_hcells - 1) && (i_cells[(cx + 1) * i_vcells + cy] == 0);
            bool ok_lu = (cx > 0)            && (cy > 0)            && (i_cells[(cx - 1) * i_vcells + (cy - 1)] == 0);
            bool ok_u  = (cy > 0)            && (i_cells[cx * i_vcells + (cy - 1)] == 0);
            bool ok_ru = (cx < i_hcells - 1) && (cy > 0)            && (i_cells[(cx + 1) * i_vcells + (cy - 1)] == 0);

            if (ok_l)
            {
                i_cells[(cx - 1) * i_vcells + cy] = nextVal;
                path_enqueue((cx - 1) * i_vcells + cy);
            }
            if (ok_r)
            {
                i_cells[(cx + 1) * i_vcells + cy] = nextVal;
                path_enqueue((cx + 1) * i_vcells + cy);
            }
            if (ok_u)
            {
                i_cells[cx * i_vcells + (cy - 1)] = nextVal;
                path_enqueue(cx * i_vcells + (cy - 1));
            }
            if (ok_d)
            {
                i_cells[cx * i_vcells + (cy + 1)] = nextVal;
                path_enqueue(cx * i_vcells + (cy + 1));
            }

            if (allowdiag && ok_ld && ok_d && ok_l)
            {
                i_cells[(cx - 1) * i_vcells + (cy + 1)] = nextVal;
                path_enqueue((cx - 1) * i_vcells + (cy + 1));
            }
            if (allowdiag && ok_lu && ok_u && ok_l)
            {
                i_cells[(cx - 1) * i_vcells + (cy - 1)] = nextVal;
                path_enqueue((cx - 1) * i_vcells + (cy - 1));
            }
            if (allowdiag && ok_rd && ok_d && ok_r)
            {
                i_cells[(cx + 1) * i_vcells + (cy + 1)] = nextVal;
                path_enqueue((cx + 1) * i_vcells + (cy + 1));
            }
            if (allowdiag && ok_ru && ok_u && ok_r)
            {
                i_cells[(cx + 1) * i_vcells + (cy - 1)] = nextVal;
                path_enqueue((cx + 1) * i_vcells + (cy - 1));
            }
        }

        // Reset wave propagation values (> 0) while preserving obstacles (< 0)
        for (int i = 0; i < i_hcells; ++i)
        {
            for (int j = 0; j < i_vcells; ++j)
            {
                if (i_cells[i * i_vcells + j] > 0)
                {
                    i_cells[i * i_vcells + j] = 0;
                }
            }
        }

        return found;
    }

    void Draw()
    {
        for (int i = 0; i < i_hcells; ++i)
        {
            for (int j = 0; j < i_vcells; ++j)
            {
                TColor col = (i_cells[i * i_vcells + j] < 0) ? 0x000000ffu : 0x00008000u;
                GR_Draw_Rectangle_Ext(
                    (float)(i_left + i * i_cellw),
                    (float)(i_top  + j * i_cellh),
                    (float)(i_left + (i + 1) * i_cellw),
                    (float)(i_top  + (j + 1) * i_cellh),
                    col, col, col, col,
                    false);
            }
        }
    }

    void Destroy()
    {
        if (i_cells != NULL)
        {
            MemoryManager::Free(i_cells);
            i_cells = NULL;
        }
    }

    void Free()
    {
        CGrid* volatile pSelf = this;
        if (pSelf != NULL)
        {
            delete pSelf;
        }
    }

    virtual ~CGrid()
    {
        if (i_cells != NULL)
        {
            MemoryManager::Free(i_cells);
        }
    }
};

YY_LAYOUT_ASSERT(sizeof(CGrid) == 36,                         "CGrid size mismatch");
YY_LAYOUT_ASSERT(offsetof(CGrid, i_left)         == 0x0004,   "CGrid::i_left offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGrid, i_top)          == 0x0008,   "CGrid::i_top offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGrid, i_cellw)        == 0x000c,   "CGrid::i_cellw offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGrid, i_cellh)        == 0x0010,   "CGrid::i_cellh offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGrid, i_hcells)       == 0x0014,   "CGrid::i_hcells offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGrid, i_vcells)       == 0x0018,   "CGrid::i_vcells offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGrid, i_cells)        == 0x001c,   "CGrid::i_cells offset mismatch");
YY_LAYOUT_ASSERT(offsetof(CGrid, i_cells_length) == 0x0020,   "CGrid::i_cells_length offset mismatch");

// ============================================================================
// Global grid table & Motion_Grid API (defined in Files/Motion/Motion_Grid.cpp)
// ============================================================================

extern CGrid** gridstruct;
extern int     gridcount;

int  Motion_Grid_Create(int left, int top, int hcells, int vcells, int cellw, int cellh);
void Motion_Grid_Destroy(int id);
void Motion_Grid_ClearAll(int id);
void Motion_Grid_ClearCell(int id, int i, int j);
void Motion_Grid_ClearRectangle(int id, int x1, int y1, int x2, int y2);
void Motion_Grid_AddCell(int id, int x, int y);
int  Motion_Grid_GetCell(int id, int x, int y);
void Motion_Grid_AddRectangle(int id, int x1, int y1, int x2, int y2);
void Motion_Grid_AddInstance(int id, CInstance* inst, bool prec);
bool Motion_Grid_Path(int id, CPath* path, int xs, int ys, int xg, int yg, bool allowdiag);
void Motion_Grid_Draw(int id);
void Motion_Grid_to_dsGrid(int _src, int _dest);
void FINALIZE_Motion_Grid();

#endif // __MOTION_GRID_H__
