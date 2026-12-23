Feature: Values are written as TOML

  @Req:REQ_FORMAT_toml_001 @TC:FORMAT_toml_0001
  Scenario: What was read is written as a text another reader of TOML reads as the same values
    Given the file "settings.toml"
      """
      name = "a map's \"own\" name"
      path = 'C:\maps\new'
      many = 9007199254740993
      half = -0.5
      on = false
      list = [1, 2, 3]
      nothing = []
      "two words" = "a key of two words"
      [size]
      width = 3
      [size.least]
      width = 1
      [[part]]
      id = 1
      [[part]]
      id = 2
      text = "line one\nline two"
      """
    When the program reads the TOML and writes "whole" of it again
    Then another reader of TOML finds in it what stood in the file

  @Req:REQ_FORMAT_toml_002 @TC:FORMAT_toml_0002
  Scenario: A value that is no table is not written as TOML
    Given the file "settings.toml" that says "name = 'map'"
    When the program reads the TOML and writes "name" of it again
    Then it refuses to write it
