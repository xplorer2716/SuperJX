// Places the boxes and the arrows of a graph with ELK: JSON on the standard input and output (RQ-DOC-007, DEC-DOC-003)
import ELK from "elkjs";
import { readFileSync } from "node:fs";

const graph = JSON.parse(readFileSync(0, "utf8"));
process.stdout.write(JSON.stringify(await new ELK().layout(graph)));
