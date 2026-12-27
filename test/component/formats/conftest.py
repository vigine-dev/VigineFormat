"""The files VigineFormat reads (REQ_FORMAT_diagram_*, form_*, document_*, identify_*, toml_*,
json_*, value_*): the program
vigineformat_formats of the build (test/component/formats/program) reads a file the scenario writes and says what it
got, line by line. The helpers of test/component/conftest.py come by the fixtures `driver` and `world`."""
import json
import os
import pathlib
import subprocess
import tomllib

import pytest
from pytest_bdd import given, parsers, then, when
from vigine_teststeps import network

PROGRAM = "vigineformat_formats" + (".exe" if os.name == "nt" else "")
RUN_WAIT = 120


def the_program(repository):
    """The program: the one VIGINEFORMAT_FORMATS names, else the one of build/debug, then of build/release."""
    named = os.environ.get("VIGINEFORMAT_FORMATS")
    if named:
        return pathlib.Path(named)
    for kind in ("debug", "release"):
        for file in sorted((repository / "build" / kind).rglob(PROGRAM)):
            if file.is_file() and os.access(file, os.X_OK):
                return file
    pytest.fail(f"no program {PROGRAM} in build/debug or build/release of {repository}: build the tree first, or set VIGINEFORMAT_FORMATS")


def of_the_text(docstring):
    """The words of a table's row stand for lines where the row says `/`."""
    return docstring.replace(" / ", "\n")


@given(parsers.re(r'the file "(?P<name>[^"]+)"$'))
def the_file(world, tmp_path, name, docstring):
    world["file"] = tmp_path / name
    world["file"].write_text(docstring + "\n", encoding="utf-8")


@given(parsers.re(r'the file "(?P<name>[^"]+)" that says "(?P<text>.*)"$'))
def the_file_of_a_row(world, tmp_path, name, text):
    world["file"] = tmp_path / name
    world["file"].write_text(of_the_text(text), encoding="utf-8")


@given(parsers.parse('the file "{name}" of these bytes'))
def the_file_of_bytes(world, tmp_path, name, docstring):
    """Hexadecimal, blanks apart; `NN*COUNT` is a byte that repeats, and what follows a # is said to the reader."""
    data = b""
    for word in " ".join(line.split("#")[0] for line in docstring.splitlines()).split():
        byte, _, count = word.partition("*")
        data += bytes.fromhex(byte) * int(count or 1)
    world["file"] = tmp_path / name
    world["file"].write_bytes(data)


def of_a_pdf(title, pages):
    """A PDF of these pages, each a list of texts, uncompressed, with the places of its objects counted."""
    kids = " ".join(f"{4 + 2 * number} 0 R" for number in range(len(pages)))
    objects = ["<< /Type /Catalog /Pages 2 0 R >>", f"<< /Type /Pages /Kids [{kids}] /Count {len(pages)} >>",
               f"<< /Title ({title}) >>"]
    for number, texts in enumerate(pages):
        content = "BT /F1 12 Tf 72 712 Td " + " ".join(f"({text}) Tj" for text in texts) + " ET\n"
        objects += [f"<< /Type /Page /Parent 2 0 R /MediaBox [0 0 612 792] /Contents {5 + 2 * number} 0 R >>",
                    f"<< /Length {len(content)} >>\nstream\n{content}endstream"]
    file, places = "%PDF-1.4\n", []
    for number, one in enumerate(objects, 1):
        places.append(len(file))
        file += f"{number} 0 obj\n{one}\nendobj\n"
    table = "".join(f"{place:010d} 00000 n \n" for place in places)
    return (f"{file}xref\n0 {len(objects) + 1}\n0000000000 65535 f \n{table}trailer\n<< /Size {len(objects) + 1} "
            f"/Root 1 0 R /Info 3 0 R >>\nstartxref\n{len(file)}\n%%EOF\n")


@given(parsers.re(r'the PDF "(?P<name>[^"]+)" entitled "(?P<title>[^"]*)" of the pages (?P<pages>.+)$'))
def the_pdf(world, tmp_path, name, title, pages):
    """Pages are parted by `/`, the texts of a page by `,`."""
    of_pages = [[text.strip() for text in page.split(",")] for page in pages.split("/")]
    world["file"] = tmp_path / name
    world["file"].write_text(of_a_pdf(title, of_pages), encoding="latin-1", newline="\n")


def ask(world, repository, *words):
    done = subprocess.run([str(the_program(repository)), *words, str(world["file"])], capture_output=True, encoding="utf-8",
                          errors="replace", timeout=RUN_WAIT, check=False, env=network.environment_beside())
    assert done.returncode == 0, f"{PROGRAM} {' '.join(words)} ended with {done.returncode}: {done.stderr[-600:]}"
    world["got"] = done.stdout.strip("\n")


@when(parsers.parse('the program reads it as the diagram "{form}"'))
def read_as_a_diagram(world, driver, form):
    ask(world, driver.repository, "diagram", form)


@when(parsers.parse('the program reads it as the 3D form "{form}"'))
def read_as_a_form(world, driver, form):
    ask(world, driver.repository, "form", form)


@when(parsers.parse("the program reads it as a document, {runs:d} texts of a page"))
def read_as_a_document(world, driver, runs):
    ask(world, driver.repository, "document", str(runs))


@when(parsers.re("the program is asked the format by its (?P<by>content|name|name and content)$"))
def asked_the_format(world, driver, by):
    ask(world, driver.repository, "identify", by.replace(" and ", "-"))


@when(parsers.parse('the program reads the TOML and writes "{key}" of it again'))
def read_and_written(world, driver, key):
    ask(world, driver.repository, "toml", key)


@when(parsers.re('the program reads (?P<source>JSON|TOML) and writes (?P<form>JSON|TOML)$'))
def read_as_and_written_as(world, driver, source, form):
    ask(world, driver.repository, "convert", f"{source.lower()}-{form.lower()}")


@when(parsers.re("the program writes as JSON the string of these bytes(?P<replacing>, with what is no text replaced)?$"))
def bytes_as_json(world, driver, replacing):
    ask(world, driver.repository, "convert", "bytes-readable" if replacing else "bytes-json")


@when(parsers.parse("the program takes the value of the file for a {kind}"))
@when(parsers.parse("the program takes the value of the file for an {kind}"))
def taken_for(world, driver, kind):
    ask(world, driver.repository, "take", kind)


@then("it gives")
def it_gives(world, docstring):
    assert world["got"] == docstring, f"it gives\n{world['got']}\nand not\n{docstring}"


@then("it gives, in any order")
def it_gives_in_any_order(world, docstring):
    """The order of nodes and edges is promised to nobody."""
    got, wanted = sorted(world["got"].splitlines()), sorted(docstring.splitlines())
    besides, missing = [one for one in got if one not in wanted], [one for one in wanted if one not in got]
    assert got == wanted, f"it gives besides {besides}, and not {missing}"


@then("another reader of TOML finds in it what stood in the file")
def another_reader_of_toml(world):
    stood, found = tomllib.loads(world["file"].read_text(encoding="utf-8")), tomllib.loads(world["got"])
    assert found == stood, f"it wrote {found}, and in the file stood {stood}"


@then("another reader of JSON finds in it")
def another_reader_of_json(world, docstring):
    found = json.loads(world["got"])
    assert found == json.loads(docstring), f"it wrote {found}"


@then("it refuses to write it")
def it_refuses(world):
    assert world["got"].startswith("refused: "), f"it wrote {world['got']!r}"


@then(parsers.re(r'it gives the text "(?P<text>.*)"$'))
def it_gives_the_text(world, text):
    assert world["got"] == text, f"it gives {world['got']!r}, not {text!r}"


@then(parsers.re("it refuses, and says (?P<words>.+)$"))
def it_refuses_and_says(world, words):
    """The words are parted by `, and `; each stands in what the library says."""
    said = world["got"]
    missing = [one for one in words.split(", and ") if one not in said]
    assert said.startswith("refused: ") and not missing, f"it says {said!r}, without {missing}"


@then(parsers.re('it says "(?P<words>[^"]+)"$'))
def it_says(world, words):
    assert world["got"] == words, f"it says {world['got']!r}, not {words!r}"


@then(parsers.parse("it gives {nodes:d} nodes, the longest way from the root {depth:d} edges long"))
def it_gives_so_many(world, nodes, depth):
    lines = world["got"].splitlines()
    above = {to: one for one, to in (line[5:].split(" -> ") for line in lines if line.startswith("edge "))}

    def far(node):
        steps = 0
        while node in above:
            node, steps = above[node], steps + 1
        return steps

    got = [line[5:].split(":")[0] for line in lines if line.startswith("node ")]
    longest = max(map(far, got))
    assert (len(got), longest) == (nodes, depth), f"it gives {len(got)} nodes, the longest way {longest} edges long"


@given(parsers.re(r'the file "(?P<name>[^"]+)" of (?P<count>\d+) lists one in another'))
def lists_in_lists(world, tmp_path, name, count):
    world["file"] = tmp_path / name
    world["file"].write_text("[" * int(count) + "]" * int(count), encoding="utf-8")


@given(parsers.re(r'the file "(?P<name>[^"]+)" of (?P<count>\d+) lines, each "(?P<line>[^"]+)"'))
def lines_of_numbers(world, tmp_path, name, count, line):
    """`N` in the line is its number."""
    world["file"] = tmp_path / name
    world["file"].write_text("".join(line.replace("N", str(number)) + "\n" for number in range(int(count))), encoding="utf-8")


@given(parsers.re(r'the file "(?P<name>[^"]+)" of a list of (?P<count>\d+) numbers$'))
def a_list_of_numbers(world, tmp_path, name, count):
    world["file"] = tmp_path / name
    world["file"].write_text(str(list(range(int(count)))), encoding="utf-8")


@then(parsers.parse("no node of it says more than {most:d} letters, and the one cut short ends with two dots"))
def no_more_letters(world, most):
    said = [line.split(": ", 1)[1] for line in world["got"].splitlines() if line.startswith("node ") and ": " in line]
    longest = max(said, key=len)
    assert len(longest) <= most and longest.endswith(".."), f"a node says {longest!r}, {len(longest)} letters"


@then("no letter of it is broken")
def no_letter_is_broken(world):
    broken = [line for line in world["got"].splitlines() if "\N{REPLACEMENT CHARACTER}" in line]
    assert not broken, f"a letter is cut in two: {broken}"
