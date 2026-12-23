Feature: VigineFormat as the engine uses it

  @Req:REQ_FORMAT_uses_001 @TC:FORMAT_uses_0001
  Scenario: A tree the value factory built is written indented or in one line, keys sorted, and reads back the same
    Given the uses program of the build
    When it runs "write"
    Then it says "round_trip" is true
    And it says "sorted" is true
    And it says "indented" is true
    And it says "compact_one_line" is true

  @Req:REQ_FORMAT_uses_002 @TC:FORMAT_uses_0002
  Scenario: A text that is not UTF-8 is written with the replacement character when the writer is asked to
    Given the uses program of the build
    When it runs "replace"
    Then it says "replaced" is true

  @Req:REQ_FORMAT_uses_003 @TC:FORMAT_uses_0003
  Scenario: A JSON text read into a value tree answers its kinds, values and missing keys, and a copy stands apart
    Given the uses program of the build
    When it runs "read"
    Then it says "kinds" is true
    And it says "values" is true
    And it says "missing_is_none" is true
    And it says "keys" is 4
    And it says "cloned" is true
    And it says "set_replaces" is true

  @Req:REQ_FORMAT_uses_004 @TC:FORMAT_uses_0004
  Scenario: The parameters of a module call are read as one JSON object, and a broken text is refused with its place
    Given the uses program of the build
    When it runs "parameters"
    Then it says "table" is true
    And it says "null_kept" is true
    And it says "keys" is 2
    And it says "broken_refused" is true
    And it says "broken_placed" is true

  @Req:REQ_FORMAT_uses_005 @TC:FORMAT_uses_0005
  Scenario: A module's API description is read from TOML, its services as an array of tables
    Given the uses program of the build
    When it runs "describe"
    Then it says "keys" is 2
    And it says "module" is true
    And it says "services" is true
    And it says "broken_refused" is true

  @Req:REQ_FORMAT_uses_006 @TC:FORMAT_uses_0006
  Scenario: A module catches the errors of a broken text by their types
    Given the uses program of the build
    When it runs "module"
    Then it says "opened" is true
    And it says "caught_by_type" is true

  @Req:REQ_FORMAT_uses_007 @Req:REQ_FORMAT_uses_008 @TC:FORMAT_uses_0007
  Scenario: A tiny PDF document is read into pages and text runs with every callback called by its own type
    Given the uses program of the build
    When it runs "pdf-tiny"
    Then it says "pages_as_expected" is true
    And it says "runs_as_expected" is true
    And it says "broken_refused" is true

  @Req:REQ_FORMAT_uses_009 @TC:FORMAT_uses_0008
  Scenario: The error of a broken document stays readable after its caller's frame is gone
    Given the uses program of the build
    When it runs "broken-kept"
    Then it says "json_place" is true
    And it says "json_reason" is true
    And it says "toml_place" is true
    And it says "toml_reason" is true

  @Req:REQ_FORMAT_uses_010 @TC:FORMAT_uses_0009 @Defect:format-edge-of-two-faces-is-given-twice
  Scenario: An edge two faces of a 3D file share is given once
    Given the uses program of the build
    When it runs "pyramid"
    Then it says "obj_edges" is 6
    And it says "ply_edges" is 6
