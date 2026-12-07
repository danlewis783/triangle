/* Exercise the Microsoft import library, DLL ABI, and DLL-owned allocation. */
#include <stdio.h>
#include <string.h>
#define REAL double
#include "triangle.h"

int main(void)
{
  struct triangulateio input = {0}, output = {0}, untouched;
  double points[] = {0.0, 0.0, 1.0, 0.0, 0.0, 1.0};
  double same[] = {1.0, 1.0, 1.0, 1.0, 1.0, 1.0};
  char switches[] = "zQ";
  int status;
  int valid;
  input.pointlist = points;
  input.numberofpoints = 3;
  status = triangulate(switches, &input, &output, NULL);
  valid = status == TRIANGLE_OK &&
          output.numberofpoints == 3 && output.numberoftriangles == 1 &&
          output.numberofcorners == 3 && output.trianglelist != NULL;
  if (valid) {
    int a = output.trianglelist[0], b = output.trianglelist[1],
        c = output.trianglelist[2];
    valid = a >= 0 && a < 3 && b >= 0 && b < 3 && c >= 0 && c < 3 &&
            a != b && b != c && c != a;
  }
  trifree((VOID *) output.pointlist);
  trifree(output.pointmarkerlist);
  trifree(output.trianglelist);
  if (!valid) {
    fprintf(stderr, "DLL returned an invalid triangle (status %d).\n",
            status);
    return 1;
  }

  /* An error is returned, and leaves the output structure as it was. */
  memset(&output, 0, sizeof(output));
  untouched = output;
  input.pointlist = same;
  status = triangulate(switches, &input, &output, NULL);
  if (status != TRIANGLE_EIDENTICAL ||
      memcmp(&output, &untouched, sizeof(output)) != 0) {
    fprintf(stderr, "DLL returned status %d for identical vertices.\n",
            status);
    return 1;
  }
  if (strcmp(tristrerror(status),
             "all input vertices are at the same location") != 0) {
    fprintf(stderr, "DLL described status %d as \"%s\".\n", status,
            tristrerror(status));
    return 1;
  }
  puts("PASS: DLL triangulation, trifree, and error status.");
  return 0;
}
