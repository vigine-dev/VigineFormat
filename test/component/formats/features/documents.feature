Feature: A document is read into its pages and their first texts

  @Req:REQ_FORMAT_document_001 @TC:FORMAT_document_0001
  Scenario: A PDF document gives its title, its pages and as many texts of each as are asked for
    Given the PDF "book.pdf" entitled "The map" of the pages one, two, three / four
    When the program reads it as a document, 2 texts of a page
    Then it gives, in any order
      """
      node doc: The map
      node page1: Page 1
      node page1#t0: one
      node page1#t1: two
      node page2: Page 2
      node page2#t0: four
      edge doc -> page1
      edge page1 -> page1#t0
      edge page1 -> page1#t1
      edge doc -> page2
      edge page2 -> page2#t0
      """

  @Req:REQ_FORMAT_document_002 @TC:FORMAT_document_0002
  Scenario: A PDF document without a title is called by the name of its file
    Given the PDF "plain.pdf" entitled "" of the pages one
    When the program reads it as a document, 1 texts of a page
    Then it gives, in any order
      """
      node doc: plain.pdf
      node page1: Page 1
      node page1#t0: one
      edge doc -> page1
      edge page1 -> page1#t0
      """
