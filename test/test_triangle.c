/*****************************************************************************/
/*                                                                           */
/*  test_triangle.c                                                          */
/*                                                                           */
/*  Unit / characterization tests for Triangle, driven through its public    */
/*  library API (triangulate()).  Uses the Unity test framework (test/unity). */
/*                                                                           */
/*  These are integration-style tests: Triangle is a monolithic file whose   */
/*  internal routines are not exposed, so we exercise it the intended way -   */
/*  feed a known input to triangulate() and assert on the output mesh.       */
/*                                                                           */
/*****************************************************************************/

#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <process.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#undef VOID                    /* triangle.h defines its own. */

#include "unity.h"

/* Must match the precision Triangle was compiled with (double by default). */
#define REAL double
#include "triangle.h"

/* --- Unity per-test fixtures (like JUnit @BeforeEach / @AfterEach) -------- */

void setUp(void)    {}
void tearDown(void) {}

/* --- Helpers ------------------------------------------------------------- */

/* Wrap a caller-owned point array as a Triangle input.  memset guarantees   */
/* every other field (attributes, segments, holes, regions) is zero/NULL.    */
static void make_input(struct triangulateio *in, REAL *points, int npoints)
{
  memset(in, 0, sizeof(*in));
  in->numberofpoints = npoints;
  in->pointlist = points;
}

/* A fresh output struct: all pointers NULL so triangulate() allocates them. */
static void make_output(struct triangulateio *out)
{
  memset(out, 0, sizeof(*out));
}

/* Release the arrays triangulate() allocated in an output struct. */
static void free_output(struct triangulateio *out)
{
  free(out->pointlist);
  free(out->pointattributelist);
  free(out->pointmarkerlist);
  free(out->trianglelist);
  free(out->triangleattributelist);
  free(out->neighborlist);
  free(out->segmentlist);
  free(out->segmentmarkerlist);
  free(out->edgelist);
  free(out->edgemarkerlist);
}

/* --- Tests --------------------------------------------------------------- */

/* The Delaunay triangulation of the 4 corners of a unit square is two        */
/* triangles over the original 4 vertices (no Steiner points).                */
void test_square_delaunay_gives_two_triangles(void)
{
  REAL square[8] = { 0,0,  1,0,  1,1,  0,1 };
  struct triangulateio in, out;

  make_input(&in, square, 4);
  make_output(&out);

  triangulate("zQ", &in, &out, NULL);   /* z: index from 0, Q: quiet */

  TEST_ASSERT_EQUAL_INT(4, out.numberofpoints);
  TEST_ASSERT_EQUAL_INT(2, out.numberoftriangles);
  TEST_ASSERT_EQUAL_INT(3, out.numberofcorners); /* linear triangles */

  free_output(&out);
}

/* A triangulated square has 5 edges (4 boundary + 1 diagonal), and the mesh  */
/* must satisfy Euler's formula V - E + F = 2 (F counts the outer face).      */
void test_square_edges_satisfy_euler(void)
{
  REAL square[8] = { 0,0,  1,0,  1,1,  0,1 };
  struct triangulateio in, out;
  int V, E, F;

  make_input(&in, square, 4);
  make_output(&out);

  triangulate("zeQ", &in, &out, NULL);  /* e: produce an edge list */

  TEST_ASSERT_EQUAL_INT(5, out.numberofedges);

  V = out.numberofpoints;
  E = out.numberofedges;
  F = out.numberoftriangles + 1;        /* + the unbounded outer face */
  TEST_ASSERT_EQUAL_INT(2, V - E + F);

  free_output(&out);
}

/* Adding a point at the centre of the square yields a 4-triangle fan with    */
/* 8 edges (4 boundary + 4 spokes) over 5 vertices.                           */
void test_square_with_centre_gives_four_triangles(void)
{
  REAL pts[10] = { 0,0,  1,0,  1,1,  0,1,  0.5,0.5 };
  struct triangulateio in, out;

  make_input(&in, pts, 5);
  make_output(&out);

  triangulate("zeQ", &in, &out, NULL);

  TEST_ASSERT_EQUAL_INT(5, out.numberofpoints);
  TEST_ASSERT_EQUAL_INT(4, out.numberoftriangles);
  TEST_ASSERT_EQUAL_INT(8, out.numberofedges);

  free_output(&out);
}

/* A maximum-area constraint must force refinement: Triangle inserts Steiner  */
/* points, so the output has strictly more vertices and triangles than the    */
/* 4-corner / 2-triangle input.  (Exact counts are algorithm-dependent, so    */
/* we assert the qualitative property rather than a brittle magic number.)    */
void test_area_constraint_adds_steiner_points(void)
{
  REAL square[8] = { 0,0,  1,0,  1,1,  0,1 };
  struct triangulateio in, out;

  make_input(&in, square, 4);
  make_output(&out);

  triangulate("zq30a0.05Q", &in, &out, NULL); /* q: quality, a: max area */

  TEST_ASSERT_GREATER_THAN_INT(4, out.numberofpoints);
  TEST_ASSERT_GREATER_THAN_INT(2, out.numberoftriangles);

  free_output(&out);
}

void test_reserved_output_is_untouched(void)
{
  REAL square[8] = { 0,0,  1,0,  1,1,  0,1 };
  struct triangulateio in, out, reserved;
  unsigned char expected[sizeof(reserved)];

  make_input(&in, square, 4);
  make_output(&out);
  make_output(&reserved);
  reserved.numberofpoints = 41;
  reserved.numberofpointattributes = 42;
  reserved.numberofedges = 43;
  memcpy(expected, &reserved, sizeof(reserved));

  triangulate("zQvC", &in, &out, &reserved);

  TEST_ASSERT_EQUAL_INT(2, out.numberoftriangles);
  TEST_ASSERT_EQUAL_MEMORY(expected, &reserved, sizeof(reserved));

  free_output(&out);
}

void test_success_returns_ok(void)
{
  REAL square[8] = { 0,0,  1,0,  1,1,  0,1 };
  struct triangulateio in, out;

  make_input(&in, square, 4);
  make_output(&out);

  TEST_ASSERT_EQUAL_INT(TRIANGLE_OK, triangulate("zQ", &in, &out, NULL));
  TEST_ASSERT_EQUAL_INT(2, out.numberoftriangles);

  free_output(&out);
}

/* Run a triangulation that must fail with `expected', and check that `out' */
/* comes back exactly as it went in.                                       */
static void assert_fails(int expected, char *switches,
                         struct triangulateio *in)
{
  struct triangulateio out;
  unsigned char before[sizeof(out)];

  memset(&out, 0xA5, sizeof(out));
  memcpy(before, &out, sizeof(out));
  TEST_ASSERT_EQUAL_INT(expected, triangulate(switches, in, &out, NULL));
  TEST_ASSERT_EQUAL_MEMORY(before, &out, sizeof(out));
}

void test_null_arguments_are_invalid_input(void)
{
  REAL square[8] = { 0,0,  1,0,  1,1,  0,1 };
  struct triangulateio in, out;

  make_input(&in, square, 4);
  make_output(&out);

  TEST_ASSERT_EQUAL_INT(TRIANGLE_EINVALIDINPUT,
                        triangulate(NULL, &in, &out, NULL));
  TEST_ASSERT_EQUAL_INT(TRIANGLE_EINVALIDINPUT,
                        triangulate("zQ", NULL, &out, NULL));
  TEST_ASSERT_EQUAL_INT(TRIANGLE_EINVALIDINPUT,
                        triangulate("zQ", &in, NULL, NULL));
}

void test_invalid_arrays_and_counts_are_reported(void)
{
  REAL square[8] = { 0,0,  1,0,  1,1,  0,1 };
  struct triangulateio in;

  make_input(&in, square, 4);
  in.numberofpoints = -4;
  assert_fails(TRIANGLE_EINVALIDINPUT, "zQ", &in);

  make_input(&in, NULL, 4);
  assert_fails(TRIANGLE_EINVALIDINPUT, "zQ", &in);

  make_input(&in, square, 4);
  in.numberofpointattributes = 1;
  assert_fails(TRIANGLE_EINVALIDINPUT, "zQ", &in);
  in.numberofpointattributes = -1;
  assert_fails(TRIANGLE_EINVALIDINPUT, "zQ", &in);

  /* Segments, holes, and regions are read only with `p'. */
  make_input(&in, square, 4);
  in.numberofsegments = 2;
  assert_fails(TRIANGLE_EINVALIDINPUT, "pzQ", &in);
  in.numberofsegments = -1;
  assert_fails(TRIANGLE_EINVALIDINPUT, "pzQ", &in);

  make_input(&in, square, 4);
  in.numberofholes = 1;
  assert_fails(TRIANGLE_EINVALIDINPUT, "pzQ", &in);

  make_input(&in, square, 4);
  in.numberofregions = 1;
  assert_fails(TRIANGLE_EINVALIDINPUT, "pzQ", &in);
}

void test_too_few_vertices_are_reported(void)
{
  REAL two[4] = { 0,0,  1,0 };
  struct triangulateio in;

  make_input(&in, two, 2);
  assert_fails(TRIANGLE_ETOOFEWVERTICES, "zQ", &in);
}

void test_nonpositive_maximum_area_is_reported(void)
{
  REAL square[8] = { 0,0,  1,0,  1,1,  0,1 };
  struct triangulateio in;

  make_input(&in, square, 4);
  assert_fails(TRIANGLE_EMAXAREA, "pza0Q", &in);
}

void test_nonfinite_coordinates_are_reported(void)
{
  REAL square[8] = { 0,0,  1,0,  1,1,  0,1 };
  struct triangulateio in;

  make_input(&in, square, 4);
  square[5] = HUGE_VAL;
  assert_fails(TRIANGLE_ENONFINITE, "zQ", &in);
  square[5] -= square[5];                       /* Infinity minus itself: NaN. */
  assert_fails(TRIANGLE_ENONFINITE, "zQ", &in);
}

/* The original recursed until the stack overflowed. */
void test_identical_vertices_are_reported(void)
{
  REAL same[8] = { 2,3,  2,3,  2,3,  2,3 };
  struct triangulateio in;

  make_input(&in, same, 4);
  assert_fails(TRIANGLE_EIDENTICAL, "zQ", &in);
}

/* The original dereferenced NULL when collinear vertices met a switch that */
/* encloses the convex hull with segments.                                  */
void test_collinear_vertices_with_hull_segments_give_no_triangles(void)
{
  REAL line[6] = { 0,0,  1,1,  2,2 };
  struct triangulateio in, out;

  make_input(&in, line, 3);
  make_output(&out);
  TEST_ASSERT_EQUAL_INT(TRIANGLE_OK, triangulate("zcQ", &in, &out, NULL));
  TEST_ASSERT_EQUAL_INT(0, out.numberoftriangles);
  TEST_ASSERT_EQUAL_INT(0, out.numberofsegments);
  free_output(&out);

  make_output(&out);
  TEST_ASSERT_EQUAL_INT(TRIANGLE_OK, triangulate("zqQ", &in, &out, NULL));
  TEST_ASSERT_EQUAL_INT(0, out.numberoftriangles);
  free_output(&out);
}

/* One of two vertices in the same place is left out of the triangulation,  */
/* and the original followed a triangle pointer it had never set when a     */
/* segment ended at that one.  Segments end at both, to be sure of it.      */
void test_segment_ending_at_a_duplicate_vertex(void)
{
  REAL points[10] = { 0,0,  1,0,  1,1,  0,1,  1,1 };
  /* The boundary of the square, and its diagonal from 0 to 4. */
  int segments[10] = { 0,1,  1,2,  2,3,  3,0,  0,4 };
  struct triangulateio in, out;

  make_input(&in, points, 5);
  in.segmentlist = segments;
  in.numberofsegments = 5;
  make_output(&out);

  TEST_ASSERT_EQUAL_INT(TRIANGLE_OK, triangulate("pzQ", &in, &out, NULL));
  TEST_ASSERT_EQUAL_INT(2, out.numberoftriangles);

  free_output(&out);
}

void test_tristrerror_describes_every_status(void)
{
  int status;

  TEST_ASSERT_EQUAL_STRING("success", tristrerror(TRIANGLE_OK));
  for (status = TRIANGLE_EMAXAREA; status <= TRIANGLE_EDEGENERATEEDGE;
       status++) {
    TEST_ASSERT_NOT_NULL(tristrerror(status));
    TEST_ASSERT_TRUE(strcmp(tristrerror(status), "unknown status code") != 0);
  }
  TEST_ASSERT_EQUAL_STRING("unknown status code", tristrerror(-1));
}

/* --- Concurrent calls ---------------------------------------------------- */

/* A refined PSLG with a hole: point location there draws on the random      */
/* number generator, which was a global variable that concurrent calls       */
/* disturbed.                                                                */

#define CONCURRENT_THREADS 4
#define CONCURRENT_RUNS 8

struct concurrent_result {
  int status;
  int points, triangles;
  REAL *pointlist;
  int *trianglelist;
};

static void concurrent_mesh(struct concurrent_result *result)
{
  REAL points[16] = { 0,0,  10,0,  10,10,  0,10,  4,4,  6,4,  6,6,  4,6 };
  int segments[16] = { 0,1,  1,2,  2,3,  3,0,  4,5,  5,6,  6,7,  7,4 };
  REAL holes[2] = { 5,5 };
  struct triangulateio in, out;

  make_input(&in, points, 8);
  in.segmentlist = segments;
  in.numberofsegments = 8;
  in.holelist = holes;
  in.numberofholes = 1;
  make_output(&out);

  result->status = triangulate("pzq30a0.05Q", &in, &out, NULL);
  result->points = out.numberofpoints;
  result->triangles = out.numberoftriangles;
  result->pointlist = out.pointlist;
  result->trianglelist = out.trianglelist;
  out.pointlist = NULL;
  out.trianglelist = NULL;
  free_output(&out);
}

static unsigned __stdcall concurrent_thread(void *argument)
{
  struct concurrent_result *results = (struct concurrent_result *) argument;
  int run;

  for (run = 0; run < CONCURRENT_RUNS; run++) {
    concurrent_mesh(&results[run]);
  }
  return 0;
}

void test_concurrent_calls_give_the_same_mesh(void)
{
  static struct concurrent_result results[CONCURRENT_THREADS][CONCURRENT_RUNS];
  struct concurrent_result expected;
  HANDLE threads[CONCURRENT_THREADS];
  int i, run;

  concurrent_mesh(&expected);
  TEST_ASSERT_EQUAL_INT(TRIANGLE_OK, expected.status);

  for (i = 0; i < CONCURRENT_THREADS; i++) {
    threads[i] = (HANDLE) _beginthreadex(NULL, 0, concurrent_thread,
                                         results[i], 0, NULL);
    TEST_ASSERT_NOT_NULL(threads[i]);
  }
  WaitForMultipleObjects(CONCURRENT_THREADS, threads, TRUE, INFINITE);
  for (i = 0; i < CONCURRENT_THREADS; i++) {
    CloseHandle(threads[i]);
  }

  for (i = 0; i < CONCURRENT_THREADS; i++) {
    for (run = 0; run < CONCURRENT_RUNS; run++) {
      struct concurrent_result *result = &results[i][run];
      TEST_ASSERT_EQUAL_INT(TRIANGLE_OK, result->status);
      TEST_ASSERT_EQUAL_INT(expected.points, result->points);
      TEST_ASSERT_EQUAL_INT(expected.triangles, result->triangles);
      TEST_ASSERT_EQUAL_MEMORY(expected.pointlist, result->pointlist,
                               2 * expected.points * sizeof(REAL));
      TEST_ASSERT_EQUAL_MEMORY(expected.trianglelist, result->trianglelist,
                               3 * expected.triangles * sizeof(int));
      free(result->pointlist);
      free(result->trianglelist);
    }
  }
  free(expected.pointlist);
  free(expected.trianglelist);
}

/* --- Runner -------------------------------------------------------------- */

int main(void)
{
  UNITY_BEGIN();
  RUN_TEST(test_square_delaunay_gives_two_triangles);
  RUN_TEST(test_square_edges_satisfy_euler);
  RUN_TEST(test_square_with_centre_gives_four_triangles);
  RUN_TEST(test_area_constraint_adds_steiner_points);
  RUN_TEST(test_reserved_output_is_untouched);
  RUN_TEST(test_success_returns_ok);
  RUN_TEST(test_null_arguments_are_invalid_input);
  RUN_TEST(test_invalid_arrays_and_counts_are_reported);
  RUN_TEST(test_too_few_vertices_are_reported);
  RUN_TEST(test_nonpositive_maximum_area_is_reported);
  RUN_TEST(test_nonfinite_coordinates_are_reported);
  RUN_TEST(test_identical_vertices_are_reported);
  RUN_TEST(test_collinear_vertices_with_hull_segments_give_no_triangles);
  RUN_TEST(test_segment_ending_at_a_duplicate_vertex);
  RUN_TEST(test_tristrerror_describes_every_status);
  RUN_TEST(test_concurrent_calls_give_the_same_mesh);
  return UNITY_END();
}
