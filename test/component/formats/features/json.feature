Feature: Values are read from JSON and written as JSON

  @Req:REQ_FORMAT_json_001 @TC:FORMAT_json_0001
  Scenario Outline: A number JSON has no word for is not written: <what>
    Given the file "numbers.toml" that says "<text>"
    When the program reads TOML and writes JSON
    Then it refuses, and says not finite

    Examples:
      | what                 | text              |
      | more than any number | far = inf         |
      | less than any number | far = -inf        |
      | no number            | odd = nan         |
      | one of a list        | list = [1.5, inf] |

  @Req:REQ_FORMAT_json_001 @TC:FORMAT_json_0002
  Scenario Outline: A string that is no text is not written: <what>
    Given the file "word" of these bytes
      """
      <bytes>
      """
    When the program writes as JSON the string of these bytes
    Then it refuses, and says UTF-8

    Examples:
      | what                       | bytes    |
      | a byte that begins nothing | 61 ff 62 |
      | a letter cut in two        | 61 d1    |

  @Req:REQ_FORMAT_json_002 @TC:FORMAT_json_0003
  Scenario: A string that is no text is written with a mark in place of what is none, when that is asked
    Given the file "word" of these bytes
      """
      61 ff 62 d1 97 e2 82
      """
    When the program writes as JSON the string of these bytes, with what is no text replaced
    Then it gives
      """
      "a�bї�"
      """

  @Req:REQ_FORMAT_json_003 @TC:FORMAT_json_0004
  Scenario Outline: What was read is written as the same text: <what>
    Given the file "value.json" that says "<text>"
    When the program reads JSON and writes JSON
    Then it gives the text "<text>"

    Examples:
      | what                     | text                                   |
      | a number alone           | 9007199254740993                       |
      | a word alone             | "map"                                  |
      | nothing alone            | null                                   |
      | an empty list            | []                                     |
      | keys out of the alphabet | {"z":1,"a":{"y":[true,null],"b":-0.5}} |

  @Req:REQ_FORMAT_json_003 @TC:FORMAT_json_0005
  Scenario: A key told twice has its last value, in the place of the first
    Given the file "value.json" that says "{"b":1,"a":2,"b":3}"
    When the program reads JSON and writes JSON
    Then it gives the text "{"b":3,"a":2}"

  @Req:REQ_FORMAT_value_001 @TC:FORMAT_value_0001
  Scenario Outline: A value taken for what it is not names both kinds: <text> for <kind>
    Given the file "value.json" that says "<text>"
    When the program takes the value of the file for <kind>
    Then it refuses, and says a <held>, and a <taken>

    Examples:
      | text | kind       | held    | taken   |
      | "3"  | an integer | string  | integer |
      | 3    | a string   | integer | string  |
      | 3    | a float    | integer | float   |
      | 1.5  | an integer | float   | integer |
      | null | a boolean  | null    | boolean |
      | []   | a table    | array   | table   |
      | {}   | an array   | table   | array   |

  @Req:REQ_FORMAT_value_001 @TC:FORMAT_value_0002
  Scenario Outline: A value taken for what it is gives itself: <text>
    Given the file "value.json" that says "<text>"
    When the program takes the value of the file for <kind>
    Then it gives the text "<given>"

    Examples:
      | text    | kind       | given      |
      | "3"     | a string   | 3          |
      | -7      | an integer | -7         |
      | 1.5     | a float    | 1.5        |
      | true    | a boolean  | true       |
      | {"a":1} | a table    | 1 keys     |
      | [1,2]   | an array   | 2 elements |
