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

  @Req:REQ_FORMAT_toml_003 @TC:FORMAT_toml_0003
  Scenario Outline: A null <where> is not written as TOML, and the refusal says where it stood
    Given the file "settings.json" that says "<text>"
    When the program reads JSON and writes TOML
    Then it refuses, and says <words>

    Examples:
      | where                  | text                        | words                 |
      | in the table           | {"width": 3, "gone": null}  | "gone", and null      |
      | in a table of a table  | {"size": {"depth": null}}   | "depth", and null     |
      | in a list              | {"list": [1, null, 2]}      | array element, and null |

  @Req:REQ_FORMAT_toml_004 @TC:FORMAT_toml_0004
  Scenario: Dates and times of TOML are read as their words
    Given the file "days.toml"
      """
      day = 1979-05-27
      hour = 07:32:00
      both = 1979-05-27T07:32:00
      far = 1979-05-27T00:32:00-07:00
      here = 1979-05-27T07:32:00Z
      """
    When the program reads TOML and writes JSON
    Then another reader of JSON finds in it
      """
      {
        "day": "1979-05-27",
        "hour": "07:32:00",
        "both": "1979-05-27T07:32:00",
        "far": "1979-05-27T00:32:00-07:00",
        "here": "1979-05-27T07:32:00Z"
      }
      """
