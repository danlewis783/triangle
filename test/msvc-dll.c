/* Exercise the Microsoft import library, DLL ABI, and DLL-owned allocation,
   and the bug fixes of this branch: an error returns a status instead of
   ending the process, and the inputs that crashed the original do not. */
#include <stdio.h>
#include <string.h>
#define REAL double
#define VOID void
#define ANSI_DECLARATORS
#include "triangle.h"

static int failures = 0;

static void check(int condition, const char *what)
{
  if (!condition) {
    fprintf(stderr, "FAILED: %s\n", what);
    failures++;
  }
}

static void free_output(struct triangulateio *out)
{
  trifree(out->pointlist);
  trifree(out->pointmarkerlist);
  trifree(out->trianglelist);
  trifree(out->segmentlist);
  trifree(out->segmentmarkerlist);
}

/* Triangulates the first count points with switches, and the segments if
   there are any.  Returns the status; out holds the mesh on success. */
static int run(char *switches, double *points, int count, int *segments,
               int segmentcount, struct triangulateio *out)
{
  struct triangulateio in;

  memset(&in, 0, sizeof(in));
  memset(out, 0, sizeof(*out));
  in.pointlist = points;
  in.numberofpoints = count;
  in.segmentlist = segments;
  in.numberofsegments = segmentcount;
  return triangulate(switches, &in, out, NULL);
}

static void triangle_and_trifree(void)
{
  struct triangulateio out;
  double points[] = {0.0, 0.0, 1.0, 0.0, 0.0, 1.0};
  char switches[] = "zQ";
  int valid;

  check(run(switches, points, 3, NULL, 0, &out) == TRIANGLE_OK,
        "a triangle gives TRIANGLE_OK");
  valid = out.numberofpoints == 3 && out.numberoftriangles == 1 &&
          out.numberofcorners == 3 && out.trianglelist != NULL;
  if (valid) {
    int a = out.trianglelist[0], b = out.trianglelist[1],
        c = out.trianglelist[2];
    valid = a >= 0 && a < 3 && b >= 0 && b < 3 && c >= 0 && c < 3 &&
            a != b && b != c && c != a;
  }
  check(valid, "a triangle gives one valid triangle");
  free_output(&out);
}

/* The original ended the process: now each call returns TRIANGLE_ERROR, and
   the next call works. */
static void error_returns_a_status(void)
{
  struct triangulateio out;
  double two[] = {0.0, 0.0, 1.0, 0.0};
  double triangle[] = {0.0, 0.0, 1.0, 0.0, 0.0, 1.0};
  char switches[] = "zQ";
  char zeroarea[] = "zQa0";

  check(run(switches, two, 2, NULL, 0, &out) == TRIANGLE_ERROR,
        "two vertices give TRIANGLE_ERROR");
  check(run(zeroarea, triangle, 3, NULL, 0, &out) == TRIANGLE_ERROR,
        "a maximum area of zero gives TRIANGLE_ERROR");
  check(run(switches, triangle, 3, NULL, 0, &out) == TRIANGLE_OK &&
            out.numberoftriangles == 1,
        "a call after an error triangulates");
  free_output(&out);
}

/* The original recursed until the stack overflowed. */
static void identical_vertices(void)
{
  struct triangulateio out;
  double points[] = {0.5, 0.5, 0.5, 0.5, 0.5, 0.5};
  char divconq[] = "zQ";
  char sweepline[] = "zQF";

  check(run(divconq, points, 3, NULL, 0, &out) == TRIANGLE_ERROR,
        "identical vertices give TRIANGLE_ERROR");
  check(run(sweepline, points, 3, NULL, 0, &out) == TRIANGLE_ERROR,
        "identical vertices give TRIANGLE_ERROR with the sweepline");
}

/* The original dereferenced NULL in markhull(). */
static void collinear_vertices(void)
{
  static char *switches[] = {"zQc", "zQq", "zQa0.5"};
  struct triangulateio out;
  double points[] = {0.0, 0.0, 1.0, 1.0, 2.0, 2.0};
  int i;

  for (i = 0; i < 3; i++) {
    check(run(switches[i], points, 3, NULL, 0, &out) == TRIANGLE_OK &&
              out.numberoftriangles == 0,
          "collinear vertices without p give no triangles");
    free_output(&out);
  }
}

/* The original read the duplicate's triangle pointer, which was never set. */
static void segment_ending_at_a_duplicate_vertex(void)
{
  struct triangulateio out;
  /* A square and a second copy of its corner (1, 0), at index 4.  One copy
     is left out of the triangulation, so both copies begin a segment: the
     original reads a segment's first endpoint's pointer. */
  double points[] = {0.0, 0.0, 1.0, 0.0, 1.0, 1.0, 0.0, 1.0, 1.0, 0.0};
  int segments[] = {1, 0, 4, 2, 2, 3, 3, 0};
  char switches[] = "pzQ";

  check(run(switches, points, 5, segments, 4, &out) == TRIANGLE_OK &&
            out.numberoftriangles == 2 && out.numberofsegments == 4,
        "a segment ending at a duplicate vertex is inserted");
  free_output(&out);
}

static void describes_statuses(void)
{
  check(strcmp(tristrerror(TRIANGLE_OK), "success") == 0,
        "tristrerror describes TRIANGLE_OK");
  check(tristrerror(TRIANGLE_ERROR) != NULL &&
            strcmp(tristrerror(TRIANGLE_ERROR), "success") != 0,
        "tristrerror describes TRIANGLE_ERROR");
}

int main(void)
{
  triangle_and_trifree();
  error_returns_a_status();
  identical_vertices();
  collinear_vertices();
  segment_ending_at_a_duplicate_vertex();
  describes_statuses();
  if (failures > 0) {
    fprintf(stderr, "%d checks failed.\n", failures);
    return 1;
  }
  puts("PASS: DLL triangulation, trifree, error statuses, and the fixed "
       "crashes.");
  return 0;
}
