import os
import re
import sys
import json
from dataclasses import dataclass, field
from typing import List, Dict, Any

@dataclass
class Token:
    kind: str
    value: str
    line: int

class OverBladeLexer:
    KEYWORDS = {"app", "view", "button", "label", "state", "on_tap", "emit", "var"}
    TOKEN_SPEC = [
        ("COMMENT", r"//.*"),
        ("STRING",  r'"[^"]*"'),
        ("NUMBER",  r"\d+(\.\d+)?"),
        ("ID",      r"[A-Za-z_][A-Za-z0-9_]*"),
        ("OP",      r"->|==|!=|<=|>=|[=+\-*/<>]"),
        ("LBRACE",  r"\{"),
        ("RBRACE",  r"\}"),
        ("LPAREN",  r"\("),
        ("RPAREN",  r"\)"),
        ("COLON",   r":"),
        ("COMMA",   r","),
        ("NEWLINE", r"\n"),
        ("SKIP",    r"[ \t\r]+"),
    ]

    def tokenize(self, code: str) -> List[Token]:
        regex = "|".join(f"(?P<{name}>{pattern})" for name, pattern in self.TOKEN_SPEC)
        line = 1
        tokens = []
        for match in re.finditer(regex, code):
            kind = match.lastgroup
            value = match.group()
            if kind == "NEWLINE":
                line += 1
            elif kind in ("SKIP", "COMMENT"):
                continue
            elif kind == "ID" and value in self.KEYWORDS:
                tokens.append(Token("KEYWORD", value, line))
            else:
                tokens.append(Token(kind, value, line))
        return tokens

@dataclass
class AppNode:
    name: str
    version: str = "1.0.0"
    states: Dict[str, Any] = field(default_factory=dict)
    ui_tree: List[Dict[str, Any]] = field(default_factory=list)
    handlers: Dict[str, List[str]] = field(default_factory=dict)

class OverBladeParser:
    def __init__(self, tokens: List[Token]):
        self.tokens = tokens
        self.pos = 0

    def current(self) -> Token:
        return self.tokens[self.pos] if self.pos < len(self.tokens) else Token("EOF", "", -1)

    def eat(self, kind: str = None, value: str = None) -> Token:
        tok = self.current()
        if kind and tok.kind != kind:
            raise SyntaxError(f"Line {tok.line}: Expected {kind}, got {tok.kind} ('{tok.value}')")
        if value and tok.value != value:
            raise SyntaxError(f"Line {tok.line}: Expected '{value}', got '{tok.value}'")
        self.pos += 1
        return tok

    def parse_app(self) -> AppNode:
        self.eat("KEYWORD", "app")
        app_name = self.eat("STRING").value.strip('"')
        self.eat("LBRACE")
        node = AppNode(name=app_name)

        while self.current().kind != "RBRACE" and self.current().kind != "EOF":
            kw = self.current().value
            if kw == "state":
                self.parse_state(node)
            elif kw == "view":
                node.ui_tree.append(self.parse_view())
            elif kw == "on_tap":
                self.parse_handler(node)
            else:
                raise SyntaxError(f"Line {self.current().line}: Unexpected token '{kw}'")

        self.eat("RBRACE")
        return node

    def parse_state(self, node: AppNode):
        self.eat("KEYWORD", "state")
        key = self.eat("ID").value
        self.eat("OP", "=")
        val_tok = self.current()
        if val_tok.kind in ("STRING", "NUMBER"):
            self.eat()
            val = val_tok.value.strip('"') if val_tok.kind == "STRING" else float(val_tok.value)
        else:
            raise SyntaxError(f"Line {val_tok.line}: Invalid state value '{val_tok.value}'")
        node.states[key] = val

    def parse_view(self) -> Dict[str, Any]:
        self.eat("KEYWORD", "view")
        view_name = self.eat("STRING").value.strip('"')
        self.eat("LBRACE")
        children = []
        while self.current().kind != "RBRACE":
            comp_type = self.eat("KEYWORD").value
            comp_text = self.eat("STRING").value.strip('"')
            props = {}
            if self.current().value == "->":
                self.eat("OP", "->")
                props["action"] = self.eat("ID").value
            children.append({"type": comp_type, "text": comp_text, **props})
        self.eat("RBRACE")
        return {"view": view_name, "elements": children}

    def parse_handler(self, node: AppNode):
        self.eat("KEYWORD", "on_tap")
        action_id = self.eat("ID").value
        self.eat("LBRACE")
        actions = []
        while self.current().kind != "RBRACE":
            self.eat("KEYWORD", "emit")
            msg = self.eat("STRING").value.strip('"')
            actions.append(f"hideo_sys_emit(\"{msg}\");")
        self.eat("RBRACE")
        node.handlers[action_id] = actions

class HideoAppBundler:
    """Compiles OverBlade AST into a hideoOS native C source & app bundle."""
    def build(self, app: AppNode, out_dir: str):
        bundle_path = os.path.join(out_dir, f"{app.name.lower().replace(' ', '_')}.happ")
        os.makedirs(bundle_path, exist_ok=True)

        # 1. Generate hideoOS Manifest
        manifest = {
            "app_name": app.name,
            "version": app.version,
            "runtime": "hideoOS-native",
            "entry": "main.c",
            "initial_state": app.states,
            "ui_layout": app.ui_tree,
        }
        with open(os.path.join(bundle_path, "manifest.json"), "w") as f:
            json.dump(manifest, f, indent=2)

        # 2. Transpile to hideoOS Native C Entrypoint
        c_lines = [
            "#include <hideo_ui.h>",
            "#include <hideo_sys.h>",
            "",
        ]
        for handler_name, body in app.handlers.items():
            c_lines.append(f"void {handler_name}(void) {{")
            for stmt in body:
                c_lines.append(f"    {stmt}")
            c_lines.append("}\n")

        c_lines.append("int hideo_main(void) {")
        c_lines.append(f'    HideoWindow *win = hideo_create_window("{app.name}");')
        for view in app.ui_tree:
            for el in view["elements"]:
                if el["type"] == "label":
                    c_lines.append(f'    hideo_add_label(win, "{el["text"]}");')
                elif el["type"] == "button":
                    cb = el.get("action", "NULL")
                    c_lines.append(f'    hideo_add_button(win, "{el["text"]}", {cb});')
        c_lines.append("    return hideo_run_loop(win);")
        c_lines.append("}")

        with open(os.path.join(bundle_path, "main.c"), "w") as f:
            f.write("\n".join(c_lines))

        print(f"[OverBlade] Built hideoOS bundle -> {bundle_path}")

def compile_obl(source_code: str, out_dir: str = "./build"):
    lexer = OverBladeLexer()
    tokens = lexer.tokenize(source_code)
    parser = OverBladeParser(tokens)
    ast = parser.parse_app()
    bundler = HideoAppBundler()
    bundler.build(ast, out_dir)

if __name__ == "__main__":
    sample_obl = '''
    // Sample OverBlade App for hideoOS
    app "BladeNotes" {
        state count = 0

        view "MainScreen" {
            label "Welcome to BladeNotes"
            button "Save Note" -> handle_save
        }

        on_tap handle_save {
            emit "NOTE_SAVED_EVENT"
        }
    }
    '''
    if len(sys.argv) > 1:
        with open(sys.argv[1], "r") as f:
            compile_obl(f.read())
    else:
        compile_obl(sample_obl)
        
