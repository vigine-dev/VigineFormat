Feature: A form of three dimensions is read into points and edges

  @Req:REQ_FORMAT_form_001 @TC:FORMAT_form_0001
  Scenario: An OBJ file gives its points and the outlines of its faces, counted from the first or back from the last
    Given the file "two.obj"
      """
      # two triangles
      v 0 0 0
      v 1 0 0
      v 0 1 0
      v 0 0 5
      v 1 0 5
      v 0 1 5
      f 1/1/1 2/2/1 3/3/1
      f -3 -2 -1
      """
    When the program reads it as the 3D form "obj"
    Then it gives
      """
      point 0 0 0
      point 1 0 0
      point 0 1 0
      point 0 0 5
      point 1 0 5
      point 0 1 5
      edge 0 1
      edge 1 2
      edge 2 0
      edge 3 4
      edge 4 5
      edge 5 3
      """

  @Req:REQ_FORMAT_form_002 @TC:FORMAT_form_0002
  Scenario: An STL text gives the corners and the outline of each triangle
    Given the file "one.stl"
      """
      solid one
      facet normal 0 0 1
      outer loop
      vertex 0 0 0
      vertex 1 0 0
      vertex 0 1 0
      endloop
      endfacet
      endsolid one
      """
    When the program reads it as the 3D form "stl"
    Then it gives
      """
      point 0 0 0
      point 1 0 0
      point 0 1 0
      edge 0 1
      edge 1 2
      edge 2 0
      """

  @Req:REQ_FORMAT_form_002 @TC:FORMAT_form_0003
  Scenario: A binary STL file gives the same
    Given the file "one.stl" of these bytes
      """
      00*80                          # the head, which says nothing
      01 00 00 00                    # one triangle
      00*8 00 00 80 3F               # its normal
      00*12
      00 00 80 3F 00*8
      00*4 00 00 80 3F 00*4
      00 00
      """
    When the program reads it as the 3D form "stl"
    Then it gives
      """
      point 0 0 0
      point 1 0 0
      point 0 1 0
      edge 0 1
      edge 1 2
      edge 2 0
      """

  @Req:REQ_FORMAT_form_003 @TC:FORMAT_form_0004
  Scenario: A PLY text gives its points by the names of their properties and the outlines of its faces
    Given the file "one.ply"
      """
      ply
      format ascii 1.0
      element vertex 3
      property float z
      property float x
      property float y
      element face 1
      property list uchar int vertex_indices
      end_header
      5 0 0
      5 1 0
      5 0 1
      3 0 1 2
      """
    When the program reads it as the 3D form "ply"
    Then it gives
      """
      point 0 0 5
      point 1 0 5
      point 0 1 5
      edge 0 1
      edge 1 2
      edge 2 0
      """

  @Req:REQ_FORMAT_form_004 @TC:FORMAT_form_0005
  Scenario: A list of points gives a point for each line, what stands after its place left out
    Given the file "scan.xyz"
      """
      # x y z red green blue
      1 2 3 255 0 0
      4.5 5 6
      """
    When the program reads it as the 3D form "xyz"
    Then it gives
      """
      point 1 2 3
      point 4.5 5 6
      """

  @Req:REQ_FORMAT_form_005 @TC:FORMAT_form_0006
  Scenario: A file of MagicaVoxel gives a point for each voxel of each of its models
    Given the file "two.vox" of these bytes
      """
      56 4F 58 20 96 00 00 00                                      # VOX, version 150
      4D 41 49 4E 00*4 28 00 00 00                                 # MAIN holds the two chunks below
      58 59 5A 49 08 00 00 00 00*4 01 00 00 00 01 02 03 01         # XYZI: one voxel, x 1, y 2, z 3
      58 59 5A 49 08 00 00 00 00*4 01 00 00 00 04 05 06 01         # XYZI: one voxel, x 4, y 5, z 6
      """
    When the program reads it as the 3D form "vox"
    Then it gives
      """
      point 1 3 2
      point 4 6 5
      """

  @Req:REQ_FORMAT_form_006 @TC:FORMAT_form_0007
  Scenario Outline: A file that holds nothing of the form <form> is not read
    Given the file "it.<form>" that says "<text>"
    When the program reads it as the 3D form "<form>"
    Then it says "not read"

    Examples:
      | form | text |
      | obj | # only a remark |
      | stl | solid of nothing |
      | ply | ply / format binary_little_endian 1.0 / element vertex 1 / end_header |
      | xyz | three words only |
      | vox | VOX |
