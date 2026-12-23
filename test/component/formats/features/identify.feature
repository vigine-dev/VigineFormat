Feature: The format of a file is told by its content first and by its name second

  @Req:REQ_FORMAT_identify_001 @TC:FORMAT_identify_0001
  Scenario Outline: The content "<text>" is told to be <format>
    Given the file "unnamed" that says "<text>"
    When the program is asked the format by its content
    Then it says "<format>"

    Examples:
      | format | text |
      | dot | digraph g { a -> b } |
      | dot | graph roads { a -- b } |
      | mermaid | flowchart LR / A --> B |
      | mermaid | graph TD / A --> B |
      | graphml | <graphml></graphml> |
      | plantuml | @startuml / A <\|-- B / @enduml |
      | json | {"a": 1} |
      | graphql | type Query { file: File } |
      | protobuf | syntax = "proto3"; |
      | sql | CREATE TABLE person (id INT); |
      | yaml | --- / name: map |
      | xml | <svg/> |
      | pdf | %PDF-1.4 |
      | openapi | openapi: 3.0.0 |
      | openapi | {"openapi": "3.0.0"} |
      | stl | solid cube / facet normal 0 0 1 |
      | ply | ply / format ascii 1.0 / end_header |
      | vox | VOX of voxels |

  @Req:REQ_FORMAT_identify_002 @TC:FORMAT_identify_0002
  Scenario Outline: A file named "it.<letters>" is told to be <format>
    Given the file "it.<letters>" that says ""
    When the program is asked the format by its name
    Then it says "<format>"

    Examples:
      | letters | format |
      | dot | dot |
      | gv | dot |
      | mmd | mermaid |
      | mermaid | mermaid |
      | graphml | graphml |
      | puml | plantuml |
      | plantuml | plantuml |
      | wsd | plantuml |
      | json | json |
      | ipynb | json |
      | gql | graphql |
      | graphql | graphql |
      | proto | protobuf |
      | sql | sql |
      | ddl | sql |
      | folded | flamegraph |
      | collapsed | flamegraph |
      | yaml | yaml |
      | YML | yaml |
      | toml | toml |
      | xml | xml |
      | PDF | pdf |
      | obj | obj |
      | stl | stl |
      | ply | ply |
      | xyz | xyz |
      | pts | xyz |
      | vox | vox |

  @Req:REQ_FORMAT_identify_003 @TC:FORMAT_identify_0003
  Scenario: A name that lies about the content is not believed
    Given the file "calls.json" that says "digraph g { a -> b }"
    When the program is asked the format by its name and content
    Then it says "dot"

  @Req:REQ_FORMAT_identify_003 @TC:FORMAT_identify_0004
  Scenario: Where the content tells nothing the name does
    Given the file "size.toml" that says "width = 3"
    When the program is asked the format by its name and content
    Then it says "toml"

  @Req:REQ_FORMAT_identify_004 @TC:FORMAT_identify_0005
  Scenario: A file neither the content nor the name of which is known is of an unknown format
    Given the file "letter.txt" that says "Good morning"
    When the program is asked the format by its name and content
    Then it says "unknown"
