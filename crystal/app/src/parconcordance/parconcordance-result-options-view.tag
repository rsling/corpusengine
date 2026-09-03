<parconcordance-result-options-view class="parconcordance-result-options-view">
    <div class="columns">
        <div class="inline-block">
            <ui-filtering-list label-id="showAttributes"
                    ref="attrs"
                    inline={true}
                    value={options.attrs}
                    name="attrs"
                    multiple={true}
                    options={store.attrList}
                    tooltip="t_id:conc_r_view_attributes"
                    on-change={onAttrsChange}>
            </ui-filtering-list>
            <div>
                <ui-radio
                        name="attr_allpos"
                        label-id="cc.displayAttrs"
                        value={options.attr_allpos}
                        on-change={onDataChange}
                        options={attrsDisplayOptions}>
                </ui-radio>
            </div>
        </div>
        <div class="inline-block">
            <ui-filtering-list
                    label-id="cc.showStructures"
                    inline=1
                    riot-value={options.structs}
                    name="structs"
                    on-change={onStructsChange}
                    multiple={true}
                    tooltip="t_id:conc_r_view_structs"
                    options={structOptions}></ui-filtering-list>
        </div>
        <div class="inline-block">
            <ui-switch
                    riot-value={data.linenumbers}
                    label-id="showLineNumbers"
                    name="linenumbers"
                    tooltip="t_id:conc_r_view_line_numbers"
                    on-change={onChangeValue}
                    class="lever-right">
            </ui-switch>
            <ui-switch
                    riot-value={options.glue}
                    label-id="cc.glue"
                    name="glue"
                    tooltip="t_id:conc_r_view_glue"
                    on-change={onDataChange}
                    class="lever-right">
            </ui-switch>
            <br>
            <button type="button" class="btn detailsBtn" onclick={onLineDetailsClick}>
                <i class="material-icons notranslate right">settings</i>
                {_("lineDetails")}
            </button>
        </div>
    </div>
    <div class="primaryButtons">
        <button type="button" class="btn btn-primary" id="btnViewSave" onclick={onSaveClick}>{_("save")}</button>
    </div>
    <floating-button on-click={onSaveClick}
            periodic=1
            refnodeid="btnViewSave"></floating-button>

    <script>
        require("concordance/concordance-line-detail-dialog.tag")

        this.mixin('feature-child')

        this.attrsDisplayOptions = [{
            value: "all",
            label: "For each token"
        },{
            value: "kw",
            label: "For KWIC only"
        }]

        updateAttributes(){
            this.options = {
                glue: this.data.glue,
                attrs: this.data.attrs.split(","),
                structs: this.data.structs.split(",").filter((e) => {
                    return e != 'g' && e.length > 0
                }),
                attr_allpos: this.data.attr_allpos
            }
        }
        this.updateAttributes()

        updateStructOptions(){
            this.structOptions = []
            this.store.structList.filter(a => {
                return a.value != "g"
            }).forEach(struct => {
                this.structOptions.push(struct)
                if(this.options.structs.includes(struct.value)){
                    let structure = this.store.corpus.structures.find(s => s.name == struct.value)
                    if(structure){
                        structure.attributes.forEach(attr => {
                            this.structOptions.push({
                                class: "listSubItem",
                                value: `${struct.value}.${attr.name}`,
                                label: attr.label || attr.name
                            })
                        }, this)
                    }
                }

            }, this)
        }
        this.updateStructOptions()
        onSaveClick(){
            let attrs = this.options.attrs.join(",")
            this.data.closeFeatureToolbar = true
            this.store.searchAndAddToHistory({
                attrs: attrs,
                glue: this.options.glue,
                attr_allpos: this.options.attr_allpos,
                structs: this.options.structs.join(",")
            })
        }

        onAttrsChange(value){
            this.options.attrs = value.length ? value : ["word"]
            this.update()
        }

        onStructsChange(value){
            // Filter out all attributes without selected parent structure
            value = value.filter(v => {
                let tmp = v.split(".")
                if(tmp.length == 2){
                    return value.includes(tmp[0])
                }
                return true
            })
            this.options.structs = value
            this.updateStructOptions()
            this.update()
        }

        onDataChange(value, name){
            this.options[name] = value
        }

        onChangeValue(value, name){
            this.store.changeValue(value, name)
            this.store.saveUserOptions([name])
        }

        onLineDetailsClick(evt){
            evt.preventUpdate = true
            Dispatcher.trigger("openDialog", {
                tag: "concordance-line-detail-dialog",
                class: "modal-line-detail",
                opts: {
                    store: this.store,
                    toknum: this.data.items[0].toknum
                },
                buttons: [{
                    label: _("save"),
                    class: "btn-primary",
                    onClick: (dialog) => {
                        dialog.contentTag.save()
                    }
                }],
                fixedFooter: 1,
                big: 1,
                tall: 1
            })
        }

        updateAttrsSelected(){
            let attrs = this.refs.attrs.refs.list.value
            $("ui-filtering-list[name='attrs'] .order", this.root).remove()
            $("ui-filtering-list[name='attrs'] .selected", this.root).each((idx, item) => {
                item.innerHTML = item.innerHTML + "<span class=\"order\">(" + (attrs.indexOf($(item).attr("data-value")) + 1) +")</span>"
            })
        }

        this.on("updated", this.updateAttrsSelected)
    </script>
</parconcordance-result-options-view>
