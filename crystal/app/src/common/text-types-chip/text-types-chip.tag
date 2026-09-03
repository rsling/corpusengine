<text-types-modal>
    <text-types ref="textTypes"
            selection={opts.selection}
            show-structures={opts.showStructures}
            disable-structure-mixing={isDef(opts.disableStructureMixing) ? opts.disableStructureMixing : true}
            on-detail-toggle={onDetailToggle}></text-types>
    <div ref="submitButton"
            class="fixed-action-btn">
        <button type="button"
                class="btn btn-primary btn-floating btn-large pulse"
                onclick={onSubmit}>
            GO
        </button>
    </div>

    <script>
        onSubmit(){
            this.modalParent.close()
            this.opts.onSubmit(this.refs.textTypes.selection)
        }

        onDetailToggle(textType){
            this.refs.submitButton.classList.toggle("hidden", !!textType)
        }
    </script>
</text-types-modal>



<text-types-chip class="text-types-chip">
    <span if={numOfTextTypes}
            onclick={onClick}
            class="link chip clickable tooltipped"
            data-tooltip="t_id:tt_chip">
        <virtual if={structureLabel}>
            {_("structure")}: {structureLabel}
        </virtual>
        <virtual if={!structureLabel}>
            {_("textTypes")}
            <span>
                <b>
                    {numOfTextTypes}
                </b>
                ({numOfValues})
            </span>
        </virtual>
        <i if={!structureLabel} class="material-icons notranslate">more_horiz</i>
    </span>

    <script>
        require("./text-types-chip.scss")
        const {AppStore} = require("core/AppStore.js")
        this.mixin("feature-child")
        this.mixin("tooltip-mixin")

        updateAttributes(){
            this.numOfTextTypes = 0
            this.numOfValues = 0
            this.structureLabel = ""
            for(let tt in this.data.tts){
                let values = this.data.tts[tt]
                this.numOfTextTypes++
                this.numOfValues += values.length
                if(values.length == 1 && values[0] === ""){
                    let structure = (AppStore.get("corpus.structures") || []).find(s => s.name == tt)
                    this.structureLabel = structure ? (structure.label || structure.name) : tt
                }
            }
        }
        this.updateAttributes()

        onClick(evt){
            Dispatcher.trigger("openDialog", {
                tag: "text-types-modal",
                title: _("textTypes"),
                fullScreen: true,
                opts: {
                    disableStructureMixing: this.opts.disableStructureMixing,
                    showStructures: this.store.feature == "concordance",
                    selection: copy(this.data.tts),
                    onSubmit: this.onSubmit
                }
            })
        }

        onSubmit(tts){
            if(!window.objectEquals(this.data.tts, tts)){
                if(isFun(this.opts.onChange)){
                    this.opts.onChange(tts)
                } else {
                    this.store.searchAndAddToHistory({
                        tts: tts
                    })
                }
            }
        }

        this.on("update", this.updateAttributes)
    </script>
</text-types-chip>
