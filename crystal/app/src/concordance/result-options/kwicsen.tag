<kwicsen class="kwicsen" data-value={sel}>
    <button type="button" 
            id="kwicsen_chip"
            ref="link"
            disabled={opts.disabled}
            class="chip tooltipped {disabled: opts.disabled}"
            data-target="kwicsen_list"
            data-tooltip={options[sel].tooltip}
            onclick={onKwicSenClick}>
        {options[sel].label}
        <i class="material-icons notranslate" aria-hidden="true">arrow_drop_down</i>
    </button>
    <ul id="kwicsen_list" class="dropdown-content">
        <li onclick={onClick} class="tooltipped" data-tooltip={options[altSel].tooltip}>
            <a pos={altSel}>
                {options[altSel].label}
            </a>
        </li>
    </ul>
    <script>
        this.tooltipExitDelay = 0
        this.tooltipPosition = "left"
        this.mixin("tooltip-mixin")
        require("./kwicsen.scss")
        this.options = {
            "kwic": {
                "label": "KWIC",
                "tooltip": _("cc.kwicTooltip")
            },
            "sen": {
                "label": _("sentence"),
                "tooltip": _("cc.sentenceTooltip")
            }
        }
        this.sel = this.opts.sel || "kwic"
        this.altSel = this.sel == "kwic" && "sen" || "kwic"

        onClick(event) {
            this.sel = event.target.attributes.pos.value
            this.altSel = this.sel == "kwic" && "sen" || "kwic"
            if (isFun(this.opts.onClick))
                this.opts.onClick(this.sel);
        }

        onKwicSenClick(evt){
            evt.preventUpdate = true
            M.Tooltip.getInstance(this.refs.link).close()
        }

        initDropdown(){
            initDropdown('#kwicsen_chip', this.root, {
                constrainWidth: false,
                coverTrigger: false
            })
        }

        this.on("mount", this.initDropdown)
    </script>
</kwicsen>
