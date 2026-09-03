<concordance-jump-to-dialog class="concordance-jump-to-dialog monospace">
    <span each={letter in data} onclick={onLetterClick} role="button" tabindex="0" onkeydown={SkE.activateOnKey}>{letter.label}</span>

    <script>
        const {ConcordanceStore} = require("concordance/ConcordanceStore.js")

        this.data = ConcordanceStore.get("raw.Sort_idx").sort( (a,b) =>{
            return a.label.localeCompare(b.label)
        })

        onLetterClick(evt){
            Dispatcher.trigger("closeDialog", "concordanceJumpTo")
            ConcordanceStore.searchAndAddToHistory({
                page: Math.floor(evt.item.letter.pos / ConcordanceStore.get("itemsPerPage") + 1)
            })
        }
    </script>
</concordance-jump-to-dialog>


<concordance-jump-to class="concordance-jump-to">
    <button type="button" class="btn" onclick={onJumpToClick}>
        {_("cc.jumpTo")}
        <i class="material-icons notranslate right" aria-hidden="true">redo</i>
    </button>

    <script>
        require("./concordance-jump-to.scss")

        onJumpToClick(){
            Dispatcher.trigger("openDialog", {
                id: "concordanceJumpTo",
                title: _("cc.jumpToTitle"),
                tag: "concordance-jump-to-dialog"
            })
        }

        this.on("mount", () => {
            Dispatcher.on("concordanceOpenJumpTo", this.onJumpToClick)
        })

        this.on("unmount", () => {
            Dispatcher.off("concordanceOpenJumpTo", this.onJumpToClick)
        })

    </script>
</concordance-jump-to>
