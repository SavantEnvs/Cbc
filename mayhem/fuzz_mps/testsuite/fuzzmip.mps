NAME          FUZZMIP
ROWS
 N  COST
 L  LIM1
 L  LIM2
 G  LIM3
 E  LIM4
COLUMNS
    MARKER                 'MARKER'                 'INTORG'
    X1        COST         1.0   LIM1         1.0
    X1        LIM3         1.0
    X2        COST         2.0   LIM1         1.0
    X2        LIM2        -1.0   LIM4         1.0
    X3        COST        -1.0   LIM4         1.0
    X3        LIM2         2.0
    MARKER                 'MARKER'                 'INTEND'
    Y1        COST        -3.0   LIM1         1.0
    Y1        LIM4         1.0
    Y2        COST         1.5   LIM2         1.0
    Y2        LIM3         2.0
RHS
    RHS       LIM1         4.0   LIM2         1.0
    RHS       LIM3         1.0   LIM4         4.0
BOUNDS
 UP BND       X1           4.0
 UP BND       X2           5.0
 UP BND       X3           6.0
 UP BND       Y1           3.5
 UP BND       Y2           2.0
ENDATA
