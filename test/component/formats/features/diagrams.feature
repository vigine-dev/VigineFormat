Feature: A diagram kept as text is read into nodes and edges

  @Req:REQ_FORMAT_diagram_001 @TC:FORMAT_diagram_0001
  Scenario: A DOT graph gives its nodes, their labels and the edges of its chains
    Given the file "calls.dot"
      """
      digraph calls {
        rankdir=LR;
        main [label="the start"];
        main -> parse -> read;
        log;
      }
      """
    When the program reads it as the diagram "dot"
    Then it gives, in any order
      """
      node main: the start
      node parse
      node read
      node log
      edge main -> parse
      edge parse -> read
      """

  @Req:REQ_FORMAT_diagram_001 @TC:FORMAT_diagram_0002
  Scenario: A DOT graph of `--` gives edges without a direction
    Given the file "roads.dot"
      """
      graph roads {
        a -- b -- c;
      }
      """
    When the program reads it as the diagram "dot"
    Then it gives, in any order
      """
      node a
      node b
      node c
      edge a -- b
      edge b -- c
      """

  @Req:REQ_FORMAT_diagram_002 @TC:FORMAT_diagram_0003 @Defect:dot-attributes-are-taken-for-nodes
  Scenario: What a DOT graph sets for all its nodes and edges is no node of it
    Given the file "boxes.dot"
      """
      digraph boxes {
        graph [bgcolor=white];
        node [shape=box];
        edge [color=gray];
        a -> b;
      }
      """
    When the program reads it as the diagram "dot"
    Then it gives, in any order
      """
      node a
      node b
      edge a -> b
      """

  @Req:REQ_FORMAT_diagram_003 @TC:FORMAT_diagram_0004
  Scenario: A Mermaid flowchart gives its shapes, its arrows and their labels
    Given the file "flow.mmd"
      """
      flowchart LR
        A[Start] --> B{Ready?}
        B -->|yes| C((Done))
        B -.-> D(Wait)
        D ==> A
        C --- E
      """
    When the program reads it as the diagram "mermaid"
    Then it gives, in any order
      """
      node A: Start
      node B: Ready?
      node C: Done
      node D: Wait
      node E
      edge A -> B
      edge B -> C: yes
      edge B -> D
      edge D -> A
      edge C -- E
      """

  @Req:REQ_FORMAT_diagram_004 @TC:FORMAT_diagram_0005
  Scenario: A GraphML file gives its nodes, labelled by their first data, and its edges
    Given the file "net.graphml"
      """
      <graphml>
        <graph id="g" edgedefault="directed">
          <node id="a"><data key="d0">Alpha</data><data key="d1">1</data></node>
          <node id="b"/>
          <edge source="a" target="b"/>
        </graph>
      </graphml>
      """
    When the program reads it as the diagram "graphml"
    Then it gives, in any order
      """
      node a: Alpha
      node b
      edge a -> b
      """

  @Req:REQ_FORMAT_diagram_005 @TC:FORMAT_diagram_0006
  Scenario: A list of edges gives an edge from the first word of a line to each other word of it
    Given the file "calls.txt"
      """
      # who calls whom
      main parse log
      // a remark of the other kind
      read
      """
    When the program reads it as the diagram "edgelist"
    Then it gives, in any order
      """
      node main
      node parse
      node log
      node read
      edge main -> parse
      edge main -> log
      """

  @Req:REQ_FORMAT_diagram_006 @TC:FORMAT_diagram_0007
  Scenario: A JSON text gives the tree of what lies in what
    Given the file "settings.json"
      """
      {"name": "map", "parts": ["one", {"deep": true}]}
      """
    When the program reads it as the diagram "json"
    Then it gives, in any order
      """
      node n0: object
      node n1: name: map
      node n2: parts
      node n3: [0] one
      node n4: [1]
      node n5: deep: true
      edge n0 -> n1
      edge n0 -> n2
      edge n2 -> n3
      edge n2 -> n4
      edge n4 -> n5
      """

  @Req:REQ_FORMAT_diagram_007 @TC:FORMAT_diagram_0008
  Scenario: A class diagram of PlantUML gives its types and their relations
    Given the file "shapes.puml"
      """
      @startuml
      abstract class Shape
      class Circle {
        +radius : int
      }
      interface Drawable
      Shape <|-- Circle
      Circle "1" --> "*" Point : has
      Circle ..|> Drawable
      @enduml
      """
    When the program reads it as the diagram "plantuml"
    Then it gives, in any order
      """
      node Shape
      node Circle
      node Drawable
      node Point
      edge Circle -> Shape
      edge Circle -> Point: has
      edge Circle -> Drawable
      """

  @Req:REQ_FORMAT_diagram_008 @TC:FORMAT_diagram_0009
  Scenario: Folded stacks give the tree of calls, a call shared by two stacks once
    Given the file "run.folded"
      """
      main;parse;read 10
      main;draw 5
      """
    When the program reads it as the diagram "flamegraph"
    Then it gives, in any order
      """
      node main: main
      node main;parse: parse
      node main;parse;read: read
      node main;draw: draw
      edge main -> main;parse
      edge main;parse -> main;parse;read
      edge main -> main;draw
      """

  @Req:REQ_FORMAT_diagram_009 @TC:FORMAT_diagram_0010
  Scenario: A GraphQL schema gives its declarations and which names which
    Given the file "schema.graphql"
      """
      type Query {
        file(name: String): File
      }
      interface Named { name: String }
      type File implements Named {
        owner: Person
        tags: [String!]!
      }
      type Person { files: [File!]! }
      union Found = File | Person
      scalar Date
      """
    When the program reads it as the diagram "graphql"
    Then it gives, in any order
      """
      node Query
      node Named
      node File
      node Person
      node Found
      node Date
      edge Query -> File
      edge File -> Named
      edge File -> Person
      edge Person -> File
      edge Found -> File
      edge Found -> Person
      """

  @Req:REQ_FORMAT_diagram_010 @TC:FORMAT_diagram_0011
  Scenario: Protobuf messages give their types and which field is of which
    Given the file "node.proto"
      """
      syntax = "proto3";
      enum Kind { NONE = 0; FILE = 1; }
      message Node {
        string name = 1;
        Kind kind = 2;
        repeated Edge edges = 3;
        map<string, Mark> marks = 4;
      }
      message Edge { Node to = 1; }
      message Mark { string text = 1; }
      """
    When the program reads it as the diagram "protobuf"
    Then it gives, in any order
      """
      node Kind
      node Node
      node Edge
      node Mark
      edge Node -> Kind
      edge Node -> Edge
      edge Node -> Mark
      edge Edge -> Node
      """

  @Req:REQ_FORMAT_diagram_011 @TC:FORMAT_diagram_0012
  Scenario: The tables of an SQL text are joined by their references
    Given the file "shop.sql"
      """
      CREATE TABLE person (
        id INT PRIMARY KEY
      );
      create table if not exists file (
        id INT,
        owner INT REFERENCES person(id)
      );
      """
    When the program reads it as the diagram "sql"
    Then it gives, in any order
      """
      node person
      node file
      edge file -> person
      """

  @Req:REQ_FORMAT_diagram_012 @TC:FORMAT_diagram_0013
  Scenario: A YAML text gives the same tree as the JSON text of the same values
    Given the file "settings.yaml"
      """
      name: map
      parts:
        - one
        - deep: true
      """
    When the program reads it as the diagram "yaml"
    Then it gives, in any order
      """
      node n0: object
      node n1: name: map
      node n2: parts
      node n3: [0] one
      node n4: [1]
      node n5: deep: true
      edge n0 -> n1
      edge n0 -> n2
      edge n2 -> n3
      edge n2 -> n4
      edge n4 -> n5
      """

  @Req:REQ_FORMAT_diagram_013 @TC:FORMAT_diagram_0014
  Scenario: A TOML text gives the tree of its tables and lists
    Given the file "settings.toml"
      """
      name = "map"
      [size]
      width = 3
      wide = false
      [[part]]
      id = 1
      """
    When the program reads it as the diagram "toml"
    Then it gives, in any order
      """
      node n0: table
      node n1: name: map
      node n2: part
      node n3: [0]
      node n4: id: 1
      node n5: size
      node n6: wide: false
      node n7: width: 3
      edge n0 -> n1
      edge n0 -> n2
      edge n2 -> n3
      edge n3 -> n4
      edge n0 -> n5
      edge n5 -> n6
      edge n5 -> n7
      """

  @Req:REQ_FORMAT_diagram_014 @TC:FORMAT_diagram_0015
  Scenario: An OpenAPI description in JSON gives its paths and what can be done on each
    Given the file "shop.json"
      """
      {"openapi": "3.0.0", "info": {"title": "Shop"},
       "paths": {"/goods": {"get": {"summary": "list them"}, "post": {"operationId": "add"}, "parameters": []}}}
      """
    When the program reads it as the diagram "openapi"
    Then it gives, in any order
      """
      node api: Shop
      node /goods: /goods
      node /goods#get: GET list them
      node /goods#post: POST add
      edge api -> /goods
      edge /goods -> /goods#get
      edge /goods -> /goods#post
      """

  @Req:REQ_FORMAT_diagram_014 @TC:FORMAT_diagram_0016
  Scenario: An OpenAPI description in YAML gives the same
    Given the file "shop.yaml"
      """
      openapi: 3.0.0
      info:
        title: Shop
      paths:
        /goods:
          get:
            summary: list them
          post:
            operationId: add
      """
    When the program reads it as the diagram "openapi"
    Then it gives, in any order
      """
      node api: Shop
      node /goods: /goods
      node /goods#get: GET list them
      node /goods#post: POST add
      edge api -> /goods
      edge /goods -> /goods#get
      edge /goods -> /goods#post
      """

  @Req:REQ_FORMAT_diagram_015 @TC:FORMAT_diagram_0017
  Scenario Outline: A text that holds nothing of the format <form> is not read
    Given the file "<name>" that says "<text>"
    When the program reads it as the diagram "<form>"
    Then it says "not read"

    Examples:
      | form | name | text |
      | dot | calls.dot |  |
      | mermaid | flow.mmd | %% only a remark |
      | graphml | net.graphml | <svg/> |
      | edgelist | calls.txt | # only a remark |
      | json | settings.json | {"name":  |
      | plantuml | shapes.puml | @startuml / @enduml |
      | flamegraph | run.folded | # only a remark |
      | graphql | schema.graphql | # only a remark |
      | protobuf | node.proto | syntax = "proto3"; |
      | sql | shop.sql | SELECT 1; |
      | yaml | settings.yaml | name: [one |
      | toml | settings.toml | name =  |
      | openapi | shop.json | {"info": {"title": "Shop"}} |

  @Req:REQ_FORMAT_diagram_016 @TC:FORMAT_diagram_0018
  Scenario Outline: Of <what> the importer of <form> gives <nodes> nodes
    Given the file "large.txt" of <what>
    When the program reads it as the diagram "<form>"
    Then it gives <nodes> nodes, the longest way from the root <depth> edges long

    Examples:
      | form | what | nodes | depth |
      | json | a list of 300 numbers | 256 | 1 |
      | yaml | 300 lines, each "keyN: 1" | 256 | 1 |
      | toml | 300 lines, each "keyN = 1" | 256 | 1 |
      | json | 20 lists one in another | 13 | 12 |
      | yaml | 20 lists one in another | 13 | 12 |
      | flamegraph | 600 lines, each "main;callN 1" | 512 | 1 |

  @Req:REQ_FORMAT_diagram_017 @TC:FORMAT_diagram_0019
  Scenario Outline: A long value of <form> is cut short on its node
    Given the file "<name>" that says "<text>"
    When the program reads it as the diagram "<form>"
    Then no node of it says more than 40 letters, and the one cut short ends with two dots

    Examples:
      | form | name | text |
      | json | long.json | {"note": "the map of a project is drawn from the store it was read into"} |
      | yaml | long.yaml | note: the map of a project is drawn from the store it was read into |
      | toml | long.toml | note = "the map of a project is drawn from the store it was read into" |
      | openapi | long.json | {"openapi": "3.0.0", "info": {"title": "the map of a project is drawn from the store it was read into"}, "paths": {"/goods": {}}} |

  @Req:REQ_FORMAT_diagram_017 @TC:FORMAT_diagram_0020 @Defect:a-cut-label-ends-in-half-a-letter
  Scenario Outline: A long value of <form> in Ukrainian is cut between two letters
    Given the file "<name>" that says "<text>"
    When the program reads it as the diagram "<form>"
    Then no letter of it is broken

    Examples:
      | form | name | text |
      | json | long.json | {"note": "мапа проєкту малюється зі сховища, до якого її прочитано"} |
      | yaml | long.yaml | note: мапа проєкту малюється зі сховища, до якого її прочитано |
      | toml | long.toml | note = "мапа: проєкт малюється зі сховища, до якого його прочитано" |
      | openapi | long.json | {"openapi": "3.0.0", "info": {"title": "мапа: проєкт малюється зі сховища, до якого його прочитано"}, "paths": {"/goods": {}}} |
