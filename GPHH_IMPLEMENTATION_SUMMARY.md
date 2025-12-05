# GPHH Implementation Summary

## Features Implemented

### 1. Crossover Rate Parameter ?
- Added `CrossoverRate` configuration parameter (default: 0.9)
- Uses `CRandom::GetFloat(0, 1)` to apply crossover probabilistically
- If random value > crossoverRate, children remain as clones of parents

**Files Modified:**
- `CGPHHCrossover.h` - Added `m_CrossoverRate` member
- `CGPHHCrossover.cpp` - Added CRandom include, probability check
- `CGPHHFactory.cpp` - Reads CrossoverRate from config
- `GPHH_CVRP.cfg` - Added CrossoverRate parameter

### 2. User-Configurable Heuristics ?
- Already implemented in codebase
- `EnabledHeuristics` - comma-separated terminal list
- `EnabledOperators` - comma-separated function list
- Leave `EnabledOperators` empty for terminal-only trees

**Available Terminals:** Dist, Demand, RC, DRC, NCC, Const
**Available Operators:** +, -, *, /, min, max

**Files Modified:**
- `GPHH_CVRP.cfg` - Documented existing parameters

### 3. Depth-1 Trees (Greedy Mode) ?
- Modified `GenerateRandomTree()` to force terminals when functions empty
- Replaced all `rand()` calls with `CRandom` for consistency
- Enables pure greedy heuristics with single terminal trees

**Files Modified:**
- `GPHHUtils.h` - Added CRandom include, checks for empty functions
- `CGPHHMutation.cpp` - Replaced rand() with CRandom
- `CGPHHCrossover.cpp` - Replaced rand() with CRandom

## Configuration Examples

### Standard GPHH:
```
TreeDepthLimit 7
CrossoverRate 0.9
PointMutationRate 0.1
SubtreeMutationRate 0.1
EnabledHeuristics Dist,Demand,RC,DRC,NCC,Const
EnabledOperators +,-,*,/,min,max
```

### Pure Distance Greedy:
```
TreeDepthLimit 1
CrossoverRate 0.0
EnabledHeuristics Dist
EnabledOperators
```

### Simple Multi-Heuristic:
```
TreeDepthLimit 2
CrossoverRate 0.5
EnabledHeuristics Dist,Demand,NCC
EnabledOperators +,-
```

## All Files Modified
1. optimizer/src/method/methods/SO/GPHH/operators/CGPHHCrossover.h
2. optimizer/src/method/methods/SO/GPHH/operators/CGPHHCrossover.cpp
3. optimizer/src/method/methods/SO/GPHH/operators/CGPHHMutation.cpp
4. optimizer/src/method/methods/SO/GPHH/CGPHHFactory.cpp
5. optimizer/src/method/methods/SO/GPHH/GPHHUtils.h
6. configurations/methods/GPHH/GPHH_CVRP.cfg

## Notes
- All random calls now use CRandom for proper seeding
- Empty EnabledOperators forces terminal-only trees
- Crossover rate of 0.0 effectively disables crossover
- No compilation errors
