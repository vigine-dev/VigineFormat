Feature: A build asked for a sanitizer carries it

  @Req:REQ_FORMAT_build_001 @TC:FORMAT_build_0001 @Defect:format-ignores-the-sanitizer
  Scenario: A build asked for the address sanitizer carries it
    Given the repository configured in a folder of its own with the sanitizer "asan"
    When the library and its uses program are built there
    Then the library calls the address sanitizer
    And the uses program answers as a program of the address sanitizer
