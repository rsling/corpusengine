<cql-builder-token-warning>
    <span if={opts.obj.warning}
            class="cb-warning tooltipped"
            data-tooltip={opts.obj.warning}
            data-position="top">
        <i class="material-icons notranslate red-text">error</i>
    </span>

    <script>
        this.tooltipMargin = 30
        this.tooltipExitDelay = 0
        this.mixin("tooltip-mixin")
    </script>
</cql-builder-token-warning>


<cql-builder-token-label>
    <span if={parent.token.label}
            class="cb-modifiers">
        {parent.token.label}:
    </span>
</cql-builder-token-label>


<cql-builder-attr-value-selector class="cql-builder-attr-value-selector">
        <ui-select riot-value={opts.attr}
                inline=1
                label={_("attribute")}
                name="attr"
                tooltip="t_id:cb_attr"
                dynamic-width=1
                options={attributeOptions}
                on-change={onAttrChange}/>
        <ui-select inline=1
                dynamic-width=1
                name="equals"
                riot-value={opts.equals}
                options={equalsOptions}
                on-change={onChange}/>
        &quot;<ui-input ref="value"
                inline=1
                dynamic-width=1
                min-width=10
                name="value"
                label-id="value"
                riot-value={opts.riotValue}
                on-change={onChange}/>&quot;
                <button hide={opts.attr != "tag"}
                        type="button"
                        ref="btn"
                        class="cb-btn-add-tag btn btn-floating tooltipped"
                        data-tooltip={_("insertTag")}
                        data-target="cb-tag-menu-{menuId}">
                    <i class="material-icons notranslate">playlist_add</i>
                </button>

    <ul id="cb-tag-menu-{menuId}" class="cb-attr-dropdown dropdown-content">
        <li each={tag in builder.corpus.wposlist}>
            <a data-value={tag.value} onclick={onInsertTagClick}>
                {tag.value + " (" + tag.label + ")"}
            </a>
        </li>
        <li class="divider" tabindex="-1"></li>
        <li if={corpus.tagsetdoc}>
            <a href={corpus.tagsetdoc} target="_blank">
                {_("showAllTags")}
                <i class="material-icons notranslate" style="margin: 0 0 0 15px;" aria-hidden="true">open_in_new</i>
            </a>
        </li>
    </ul>

    <script>
        this.token = this.parent.token
        this.builder = this.parent.builder
        this.corpus = this.builder.corpus

        this.mixin("tooltip-mixin")

        this.attributeOptions = this.corpus.attributes.map(a => {a.label = a.label_en; return a})
        this.equalsOptions = [{
                value: "=",
                label: "="
            }, {
                value: "!=",
                label: "!="
            }
        ]
        this.tagOptions = this.builder.corpus.wposlist.map(w => {
            return {
                label: w.value + " (" + w.label + ")",
                value: w.value
            }
        })
        this.menuId = Math.round(Math.random() * 1000000)

        onAttrChange(value, name){
            if(value == "tag"){
                this.opts.riotValue = this.tagOptions[0].value
            }
            this.onChange(value, name)
            this.update()
        }

        onChange(value, name){
            this.opts.onChange(value, name)
        }

        onInsertTagClick(evt){
            this.opts.onChange($(evt.target).data("value"), "value")
        }

        this.on("mount", () => {
            $(this.refs.btn).dropdown({constrainWidth: false})
        })
    </script>
</cql-builder-attr-value-selector>


<cql-builder-modifiers>
    <span if={token.optional}
            class="cb-modifiers">?</span>
    <cql-builder-repeat if={token.repeat}
            token={token}
            builder={builder}/>
    <script>
        this.token = this.parent.token
        this.builder = this.parent.builder
    </script>
</cql-builder-modifiers>


<cql-builder-repeat class="cql-builder-repeat">
    <virtual if={token.edit}>
        <span class="cb-modifiers">&#123;</span>
        <ui-select inline=1
                dynamic-width=1
                name="type"
                riot-value={type}
                options={distanceOptions}
                on-change={onTypeChange}/>
        &nbsp;
        <ui-input if={type == "exactly"}
                inline=1
                dynamic-width=1
                type="number"
                min=0
                max=100
                riot-value={repeat.min}
                name="exactly"
                on-change={onRepeatChange}/>
        <ui-input if={type == "min" || type == "fromTo"}
                inline=1
                dynamic-width=1
                type="number"
                min=0
                max=100
                riot-value={repeat.min}
                name="min"
                on-change={onRepeatChange}/>
        <span if={type == "fromTo"}>→&nbsp;</span>
        <ui-input if={type == "max" || type == "fromTo"}
                inline=1
                min=0
                max=100
                type="number"
                dynamic-width=1
                riot-value={repeat.max}
                name="max"
                on-change={onRepeatChange}/>
        <span class="cb-modifiers">&#125;</span>
    </virtual>
    <virtual if={!token.edit}>
        <span class="cb-modifiers">{builder.getRepeatString(token)}</span>
    </virtual>

    <script>
        this.builder = this.parent.builder
        this.token = this.parent.token
        this.repeat = this.token.repeat

        this.type = "exactly"
        if(!isDef(this.repeat.min)){
            this.type = "max"
        } else if(!isDef(this.repeat.max)){
            this.type = "min"
        } else if(this.repeat.min != this.repeat.max){
            this.type = "fromTo"
        }
        this.distanceOptions = ["fromTo", "exactly", "min", "max"].map(d => {
            return {
                label: _(d),
                value: d
            }
        })

        onTypeChange(type){
            this.type = type
            delete this.repeat.max
            delete this.repeat.min
            if(this.type == "min" || this.type == "fromTo"){
                this.repeat.min = 1
            }
            if(this.type == "max" || this.type == "fromTo"){
                this.repeat.max = 1
            }
            this.update()
        }

        onRepeatChange(value, name){
            value = Math.min(value, 100)
            value = Math.max(value, 0)
            if(name == "exactly"){
                this.repeat.min = value
                this.repeat.max = value
            } else{
                this.repeat[name] = value
            }
            this.builder.validate()
            this.parent.update()
        }
    </script>
</cql-builder-repeat>

<cql-builder-toolbar>
    <div class="cb-token-toolbar background-color-blue-200">
        <virtual if={token.edit}>
            <span if={!opts.hideRepeat}
                    class="cb-token-optional-btn {active: token.optional} tooltipped"
                    data-tooltip={_("optionalTokenTip")}>
                <span class="cb-toolbar-icon {disabled: token.repeat}"
                        style="font-size: 18px; font-weight: bold;"
                        onclick={onOptionalClick}>?</span>
            </span>
            <span if={!opts.hideOptional}
                    class="cb-token-repeat-btn  {active: token.repeat} tooltipped"
                    data-tooltip={_("repeatTokenTip")}>
                <i class="cb-toolbar-icon material-icons {disabled: token.optional || token.label}"
                        onclick={onRepeatClick}>autorenew</i>
            </span>
            <span class="cb-token-label-btn  {active: token.label || showLabelInput} tooltipped"
                    data-tooltip={_("labelTokenTip")}>
                <i class="cb-toolbar-icon material-icons {disabled: token.repeat}"
                        ref="label"
                        onclick={onLabelClick}>label</i>
            </span>
            <ui-select if={showLabelSelect}
                    ref="labelInput"
                    inline=1
                    name="label"
                    dynamic-width=1
                    riot-value={token.label}
                    options={labelOptions}
                    on-change={onLabelChange}/>
            <i if={token.edit && token.label}
                    class="material-icons material-clickable cb-remove-label-btn"
                    onclick={onRemoveLabelClick}>close</i>
            <span if={token.helpUrl}
                    class="cb-toolbar-info-icon">
                <a href="{token.helpUrl}" target="_blank" role="button">
                    <i class="cb-toolbar-icon material-icons">info_outline</i>
                </a>
            </span>
        </virtual>
    </div>

    <script>
        this.builder = this.parent.builder
        this.token = this.parent.token
        this.dialog = this.parent.parent

        this.mixin("tooltip-mixin")

        this.labelOptions = []
        for(let i = 1 ; i < 11; i++){
            this.labelOptions.push({value: i, label: i})
        }

        onOptionalClick(){
            if(this.token.repeat){
                return
            }
            this.token.optional = !this.token.optional
            this.onChange()
        }

        onRepeatClick(){
            if(this.token.optional || this.token.label){
                return
            }
            if(this.token.repeat){
                this.token.repeat = null
            } else {
                this.token.repeat = {
                    min: 1,
                    max: 1
                }
            }
            this.onChange()
        }

        onLabelClick(){
            if(this.token.repeat){
                return
            }
            this.showLabelSelect = !this.showLabelSelect
            this.token.label = this.showLabelSelect ? 1 : ""
            this.onChange()
        }

        onLabelChange(value){
            this.token.label = value
            this.onChange()
        }

        onRemoveLabelClick(evt){
            this.showLabelSelect = false
            this.token.label = ""
            this.onChange()
        }

        onChange(){
            this.parent.update()
            this.dialog.onChange()
        }
    </script>
</cql-builder-toolbar>



<cql-builder-token-standard class="cql-builder-token cql-builder-token-standard cb-has-toolbar {edit: token.edit}">
    <div class="cb-name">{_("standardToken")}</div>
    <cql-builder-token-warning obj={token}/>
    <span class="card-panel">
        <cql-builder-toolbar token={token} builder={builder}/>
        <div class="cb-token-content">
            <cql-builder-token-label/>
            <span class="cb-bracket">[</span>
            <span if={token.edit}
                    each={part, idx in token.parts}
                    class="cb-part cb-part-{idx + 1} {canHighlight: token.parts.length > 1}">
                <ui-select if={idx > 0}
                        inline=1
                        dynamic-width=1
                        name="andOr"
                        riot-value={part.andOr}
                        options={andOrOptions}
                        on-change={onPartChange.bind(this, part)}/>
                <span class="cb-part-content">
                    <cql-builder-attr-value-selector attr={part.attr}
                            equals={part.equals}
                            riot-value={part.value}
                            on-change={onPartChange.bind(this, part)}/>
                    <button if={token.parts.length > 1}
                                type="button"
                                class="cb-part-remove-btn btn btn-floating btn-small"
                                onclick={onRemovePartClick}>
                        <i class="material-icons notranslate">close</i>
                    </button>
                </span>
            </span>
            <span if={!token.edit}
                    class="cb-part">
                {builder.getStandardTokenString(token)}
            </span>
            <cql-builder-and-or-icon if={token.edit}
                    class="material-clickable"
                    onclick={onPartAddClick}/>
            <span class="cb-bracket">]</span>
            <cql-builder-modifiers/>
        </div>
    </span>


    <script>
        this.token = this.opts.token
        this.builder = this.opts.builder

        this.andOrOptions = [{
            value: "&",
            label: _("and")
        }, {
            value: "|",
            label: _("or")
        }]

        onPartAddClick(){
            this.token.parts.push({
                attr: this.builder.defaultAttribute,
                value: "",
                equals: "=",
                icase: false,
                andOr: "&"
            })
            this.parent.onChange()
        }

        onRemovePartClick(evt){
            this.token.parts.splice(evt.item.idx, 1)
            this.parent.onChange()
        }

        onPartChange(part, value, name){
            part[name] = value
            this.parent.onChange()
        }
    </script>
</cql-builder-token-standard>


<cql-builder-token-any class="cql-builder-token cql-builder-token-any cb-has-toolbar {edit: token.edit}">
    <div class="cb-name">{_("anyToken")}</div>
    <cql-builder-token-warning obj={token}/>
    <span class="card-panel">
        <cql-builder-toolbar token={token} builder={builder}/>
        <div class="cb-token-content">
            <cql-builder-token-label/>
            <span class="cb-bracket">[]</span>
            <cql-builder-modifiers/>
        </div>
    </span>

    <script>
        this.token = this.opts.token
        this.builder = this.opts.builder
    </script>
</cql-builder-token-any>


<cql-builder-token-distance class="cql-builder-token cql-builder-token-distance {edit: token.edit}">
    <div class="cb-name">{_("distance")}</div>
    <span class="card-panel">
        <div class="cb-token-content">
            <span class="cb-bracket">[]</span>
            <cql-builder-repeat/>
        </div>
    </span>

    <script>
        this.builder = this.opts.builder
        this.token = this.opts.token
    </script>
</cql-builder-token-distance>


<cql-builder-token-structure class="cql-builder-token cql-builder-token-structure cb-has-toolbar {edit: token.edit}">
    <div class="cb-name">{_("structure")}</div>
    <cql-builder-token-warning obj={token}/>
    <span class="card-panel">
        <cql-builder-toolbar token={token} builder={builder}/>
        <div class="cb-token-content">
            <cql-builder-token-label/>
            <span class="cb-bracket">&lt;</span>
            <virtual if={token.edit}>
                <ui-filtering-list inline=1
                        dynamic-width=1
                        min-width=6
                        name="name"
                        riot-value={structure.name}
                        floating-dropdown=1
                        value-in-search=1
                        open-on-focus=1
                        options={builder.structOptions}
                        on-change={onOptionChange}/>
                &nbsp;
                <ui-select if={token.structure}
                        inline=1
                        dynamic-width=1
                        riot-value={structure.range}
                        name="range"
                        options={structRangeOptions}
                        on-change={onOptionChange}/>
            </virtual>
            <virtual if={!token.edit}>
                {builder.getStructureString(token).slice(1,-1)}
            </virtual>
            <span class="cb-bracket">&gt;</span>
            <cql-builder-modifiers/>
        </div>
    </span>

    <script>
        this.builder = this.opts.builder
        this.token = this.opts.token
        this.structure = this.token.structure
        this.structRangeOptions = ["whole", "startOf", "endOf"].map(s => {
            return {
                label: _(s),
                value: s
            }
        })

        onOptionChange(value, name){
            this.structure[name] = value
            this.parent.onChange()
            this.update()
        }
    </script>
</cql-builder-token-structure>


<cql-builder-token-or class="cql-builder-token cql-builder-token-or">
    <div class="cb-name">{_("or")}</div>
    <cql-builder-token-warning obj={token}/>
    <span class="card-panel">
        <div class="cb-token-content">
            <span class="cb-bracket">|</span>
        </div>
    </span>

    <script>
        this.token = this.opts.token
        this.builder = this.opts.builder
    </script>
</cql-builder-token-or>


<cql-builder-token-within class="cql-builder-token cql-builder-token-within">
    <div class="cb-name">within</div>
    <cql-builder-token-warning obj={token}/>
    <span class="card-panel">
        <div class="cb-token-content">
            within
        </div>
    </span>

    <script>
        this.token = this.opts.token
        this.builder = this.opts.builder
    </script>
</cql-builder-token-within>


<cql-builder-token-containing class="cql-builder-token cql-builder-token-containing">
    <div class="cb-name">containing</div>
    <cql-builder-token-warning obj={token}/>
    <span class="card-panel">
        <div class="cb-token-content">
            containing
        </div>
    </span>

    <script>
        this.token = this.opts.token
        this.builder = this.opts.builder
    </script>
</cql-builder-token-containing>


<cql-builder-token-meet class="cql-builder-token cql-builder-token-meet cb-has-toolbar {edit: token.edit}">
    <div class="cb-name">meet</div>
    <cql-builder-token-warning obj={token}/>
    <span class="card-panel">
        <cql-builder-toolbar token={token} builder={builder}/>
        <div class="cb-token-content">
            <cql-builder-token-label/>
            <span class="cb-bracket">(</span>
            <virtual if={token.edit}>
                <span class="cb-block-wrapper">
                    <label>{_("meetWhat")}</label>
                    <cql-builder-attr-value-selector attr={meet.attr1}
                                equals={meet.equals1}
                                riot-value={meet.value1}
                                on-change={onMeetPartChange.bind(this, 1)}/>
                </span>
                <span class="cb-block-wrapper cb-meet-middle-block">
                    <label>{_("meetCondition")}</label>
                    <cql-builder-attr-value-selector attr={meet.attr2}
                                equals={meet.equals2}
                                riot-value={meet.value2}
                                on-change={onMeetPartChange.bind(this, 2)}/>
                </span>
                &nbsp;
                <ui-input inline=1
                        type="number"
                        label-id="left"
                        riot-value={meet.left}
                        min=0
                        max=100
                        name="left"
                        on-change={onNumberChange}/>
                <ui-input inline=1
                        type="number"
                        label-id="right"
                        riot-value={meet.right}
                        min=0
                        max=100
                        name="right"
                        on-change={onNumberChange}/>
            </virtual>
            <virtual if={!token.edit}>
                {builder.getMeetString(token).slice(1,-1)}
            </virtual>
            <span class="cb-bracket">)</span>
            <cql-builder-modifiers/>
        </div>
    </span>

    <script>
        this.builder = this.opts.builder
        this.token = this.opts.token
        this.meet = this.token.meet

        onMeetPartChange(part, value, name){
            this.onChange(value, name + part)
        }

        onNumberChange(value, name){
            this.onChange(Math.abs(value), name)
        }

        onChange(value, name){
            this.meet[name] = value
            this.parent.onChange()
            this.update()
        }
    </script>
</cql-builder-token-meet>


<cql-builder-token-thesaurus  class="cql-builder-token cql-builder-token-thesaurus cb-has-toolbar {edit: token.edit}">
    <div class="cb-name">Thesaurus</div>
    <cql-builder-token-warning obj={token}/>
    <span class="card-panel">
        <cql-builder-toolbar token={token} builder={builder}/>
        <div class="cb-token-content">
            <cql-builder-token-label/>
            <virtual if={token.edit}>
                <ui-input dynamic-width=1
                        inline=1
                        label={_("lemma")}
                        name="lemma"
                        riot-value={thesaurus.lemma}
                        on-change={onChange}/>
                <ui-select dynamic-width=1
                        inline=1
                        label={capitalize(_("pos"))}
                        name="lpos"
                        riot-value={thesaurus.lpos}
                        options={lposOptions}
                        on-change={onChange}/>
                <ui-select dynamic-width=1
                        inline=1
                        label={_("corpus")}
                        name="corpusFlag"
                        riot-value={thesaurus.corpusFlag}
                        tooltip="thesCorpTip"
                        options={corpusFlagOptions}
                        on-change={onChange}/>
                <ui-input dynamic-width=1
                        inline=1
                        type="number"
                        min=1
                        label={_("count")}
                        tooltip="thesCntTip"
                        name="count"
                        riot-value={thesaurus.count}
                        on-change={onChange}/>
            </virtual>
            <virtual if={!token.edit}>
                {builder.getThesaurusString(token)}
            </virtual>
            <cql-builder-modifiers/>
        </div>
    </span>

    <script>
        const {AppStore} = require("core/AppStore.js")

        this.builder = this.opts.builder
        this.token = this.opts.token
        this.thesaurus = this.token.thesaurus

        this.lposOptions = AppStore.getActualCorpus().lposlist

        this.corpusFlagOptions = [{
            label: _("refCorpusRec"),
            value: ""
        }, {
            label: _("currentCorpus"),
            value: "~"
        }]

        if(!this.thesaurus.lpos){
            this.thesaurus.lpos = this.lposOptions[0].value
        }

        onChange(value, name){
            this.thesaurus[name] = value
            this.parent.onChange()
            this.update()
        }
    </script>
</cql-builder-token-thesaurus>


<cql-builder-token-wordsketch class="cql-builder-token cql-builder-token-wordsketch cb-has-toolbar {edit: token.edit}">
    <div class="cb-name">Wordsketch</div>
    <cql-builder-token-warning obj={token}/>
    <span class="card-panel">
        <cql-builder-toolbar token={token} builder={builder}/>
        <div class="cb-token-content">
            <cql-builder-token-label/>
            <span class="cb-bracket">[</span>
            <virtual if={token.edit}>
                 <ui-input inline=1
                        label={_("headword")}
                        dynamic-width=1
                        riot-value={wordsketch.headword}
                        name="headword"
                        on-change={onWordsketchChange}/>
                &nbsp;
                <ui-input inline=1
                        label={_("relation")}
                        dynamic-width=1
                        riot-value={wordsketch.relation}
                        name="relation"
                        on-change={onWordsketchChange}/>
                &nbsp;
                <ui-input inline=1
                        label={_("collocation")}
                        dynamic-width=1
                        riot-value={wordsketch.collocation}
                        name="collocation"
                        on-change={onWordsketchChange}/>
                &nbsp;
            </virtual>
            <virtual if={!token.edit}>
                {builder.getWordsketchString(token)}
            </virtual>
            <span class="cb-bracket">]</span>
            <cql-builder-modifiers/>
        </div>
    </span>

    <script>
        const {AppStore} = require("core/AppStore.js")

        this.builder = this.opts.builder
        this.token = this.opts.token
        this.wordsketch = this.token.wordsketch

        this.structOptions = AppStore.getActualCorpus().structures.filter(s => {
            return s.value != "g"
        }).map(s => {
            return {
                value: s.name,
                label: s.label || s.name
            }
        })
        if(!this.token.structure){
            this.token.structure = this.structOptions[0].value
        }

        onWordsketchChange(value, name){
            this.wordsketch[name] = value
            this.parent.onChange()
            this.update()
        }
    </script>
</cql-builder-token-wordsketch>

<cql-builder-and-or-icon>
    <svg
       width="101.50977mm"
       height="101.50978mm"
       viewBox="0 0 101.50977 101.50978"
       version="1.1"
       xmlns="http://www.w3.org/2000/svg"
       xmlns:svg="http://www.w3.org/2000/svg">
      <sodipodi:namedview
         id="namedview7"
         pagecolor="#ffffff"
         bordercolor="#000000"
         borderopacity="0.25"/>
      <defs
         id="defs2"/>
      <g id="layer1"
         transform="translate(-56.929689,-178.16993)">
        <g
           aria-label="AND"
           id="text10516"
           transform="translate(3.2170567,0.4962624)">
          <path
             d="m 92.505485,217.81947 q 0.134126,0.36884 0.134126,0.60356 0.01677,0.21796 -0.11736,0.33532 -0.134126,0.11736 -0.452676,0.15089 -0.301784,0.0335 -0.821523,0.0335 -0.519739,0 -0.838288,-0.0335 -0.301784,-0.0168 -0.469442,-0.0671 -0.150892,-0.0671 -0.234721,-0.16766 -0.06706,-0.10059 -0.134126,-0.25149 l -1.861,-5.28121 H 78.69049 l -1.777172,5.21415 q -0.0503,0.15089 -0.134126,0.26825 -0.08383,0.1006 -0.251487,0.18443 -0.150892,0.0671 -0.452676,0.10059 -0.285018,0.0335 -0.754459,0.0335 -0.486208,0 -0.804757,-0.0503 -0.301784,-0.0335 -0.435911,-0.1509 -0.11736,-0.11736 -0.11736,-0.33531 0.01677,-0.23472 0.150892,-0.60357 l 7.276345,-20.15246 q 0.06706,-0.18442 0.167658,-0.30178 0.11736,-0.11736 0.318549,-0.18442 0.217955,-0.0671 0.536505,-0.0838 0.335315,-0.0335 0.838288,-0.0335 0.536505,0 0.888586,0.0335 0.352082,0.0168 0.570037,0.0838 0.217955,0.0671 0.335315,0.20119 0.11736,0.11736 0.184423,0.30178 z m -9.338534,-17.78849 h -0.01677 l -3.738767,10.81393 h 7.544597 z"
             id="path10630" />
          <path
             d="m 112.52382,217.65181 q 0,0.33531 -0.11736,0.57003 -0.1006,0.23473 -0.28502,0.38562 -0.16766,0.15089 -0.38561,0.21795 -0.21796,0.0671 -0.43591,0.0671 h -0.92212 q -0.43591,0 -0.77123,-0.0838 -0.31855,-0.1006 -0.62033,-0.33532 -0.28502,-0.25149 -0.5868,-0.67063 -0.28502,-0.41914 -0.6371,-1.07301 l -6.84044,-12.33961 q -0.5365,-0.95565 -1.089773,-1.99512 -0.536504,-1.05625 -1.005946,-2.04543 h -0.03353 q 0.03353,1.20714 0.0503,2.46457 0.01677,1.25743 0.01677,2.4981 v 13.09407 q 0,0.11736 -0.06706,0.23472 -0.06706,0.10059 -0.234721,0.16766 -0.150892,0.0503 -0.419144,0.0838 -0.251487,0.0503 -0.653866,0.0503 -0.402378,0 -0.67063,-0.0503 -0.251487,-0.0335 -0.402379,-0.0838 -0.150892,-0.0671 -0.217955,-0.16766 -0.06706,-0.11736 -0.06706,-0.23472 V 198.388 q 0,-0.67063 0.368847,-0.95565 0.368847,-0.28502 0.804757,-0.28502 h 1.374793 q 0.486208,0 0.804757,0.0838 0.335316,0.0838 0.5868,0.28502 0.26825,0.18442 0.50297,0.5365 0.25149,0.33532 0.53651,0.85506 l 5.26445,9.52295 q 0.48621,0.87182 0.93888,1.71011 0.45268,0.82153 0.87182,1.62628 0.41915,0.80476 0.82152,1.59275 0.41915,0.77123 0.82153,1.55922 h 0.0168 q -0.0335,-1.3245 -0.0503,-2.74959 0,-1.44186 0,-2.76635 v -11.76957 q 0,-0.11736 0.0671,-0.21796 0.0671,-0.10059 0.21795,-0.16766 0.16766,-0.0838 0.41915,-0.11736 0.26825,-0.0335 0.68739,-0.0335 0.36885,0 0.6371,0.0335 0.26826,0.0335 0.41915,0.11736 0.15089,0.0671 0.21795,0.16766 0.0671,0.1006 0.0671,0.21796 z"
             id="path10632" />
          <path
             d="m 134.97319,207.67617 q 0,2.81665 -0.72093,4.92914 -0.72093,2.09572 -2.11249,3.48728 -1.37479,1.3748 -3.38668,2.06219 -2.0119,0.6874 -4.79501,0.6874 h -4.59383 q -0.38561,0 -0.73769,-0.25149 -0.33532,-0.26825 -0.33532,-0.92212 v -19.3477 q 0,-0.65386 0.33532,-0.90535 0.35208,-0.26825 0.73769,-0.26825 h 4.91237 q 2.81665,0 4.76148,0.73769 1.94483,0.72093 3.25256,2.09573 1.3245,1.35802 1.99513,3.30285 0.6874,1.94483 0.6874,4.39263 z m -3.03461,0.11736 q 0,-1.7604 -0.43591,-3.26932 -0.43591,-1.52569 -1.37479,-2.63223 -0.92212,-1.10654 -2.34721,-1.72687 -1.42509,-0.62033 -3.6717,-0.62033 h -2.93401 v 16.88313 h 2.96754 q 2.07895,0 3.50404,-0.51974 1.4251,-0.51974 2.38074,-1.59275 0.95565,-1.07301 1.4251,-2.68252 0.4862,-1.62628 0.4862,-3.83937 z"
             id="path10634" />
        </g>
        <g
           aria-label="OR"
           id="text10520"
           style="font-size:34.3363px;line-height:1.9em;font-family:Calibri;-inkscape-font-specification:'Calibri, Normal';fill:#004b69;stroke-width:1.73824"
           transform="translate(3.2170567,0.4962624)">
          <path
             d="m 103.85591,251.03888 q 0,2.63222 -0.62033,4.74471 -0.62033,2.11249 -1.861,3.60464 -1.2239,1.47539 -3.084904,2.28015 -1.861,0.78799 -4.342335,0.78799 -2.447802,0 -4.24174,-0.72093 -1.777172,-0.7377 -2.950776,-2.12925 -1.156838,-1.39156 -1.726874,-3.45375 -0.570036,-2.06219 -0.570036,-4.74472 0,-2.56516 0.620333,-4.66088 0.620334,-2.09572 1.861001,-3.55434 1.240667,-1.47539 3.101668,-2.26338 1.861,-0.80476 4.342334,-0.80476 2.397506,0 4.174677,0.72093 1.777172,0.72093 2.950772,2.11248 1.19037,1.3748 1.76041,3.42022 0.5868,2.02866 0.5868,4.66089 z m -3.0346,0.20119 q 0,-1.84424 -0.33532,-3.42022 -0.31855,-1.59275 -1.089773,-2.74959 -0.75446,-1.1736 -2.028658,-1.82747 -1.274199,-0.65386 -3.151965,-0.65386 -1.877767,0 -3.151965,0.70416 -1.274199,0.70416 -2.078956,1.87777 -0.787991,1.1736 -1.140072,2.74958 -0.335316,1.55922 -0.335316,3.28609 0,1.9113 0.31855,3.52082 0.318549,1.60951 1.073009,2.78311 0.75446,1.15684 2.011893,1.81071 1.274198,0.6371 3.185496,0.6371 1.894532,0 3.185497,-0.70417 1.290964,-0.70416 2.078956,-1.89453 0.787994,-1.20713 1.123304,-2.78312 0.33532,-1.57598 0.33532,-3.33638 z"
             id="path10637" />
          <path
             d="m 122.88506,261.70191 q 0,0.13412 -0.0503,0.23472 -0.0503,0.10059 -0.21796,0.16766 -0.16766,0.0671 -0.46944,0.10059 -0.30178,0.0335 -0.80476,0.0335 -0.43591,0 -0.72093,-0.0335 -0.26825,-0.0335 -0.43591,-0.10059 -0.16765,-0.0838 -0.26825,-0.21796 -0.0838,-0.13413 -0.15089,-0.33531 l -1.99513,-5.11356 q -0.35208,-0.87183 -0.73769,-1.59275 -0.36885,-0.7377 -0.88859,-1.25744 -0.51974,-0.5365 -1.2239,-0.82152 -0.70416,-0.30178 -1.69334,-0.30178 h -1.92806 v 9.23794 q 0,0.13412 -0.0838,0.23472 -0.0671,0.10059 -0.23472,0.16766 -0.1509,0.0503 -0.43591,0.0838 -0.26826,0.0503 -0.6874,0.0503 -0.41915,0 -0.70416,-0.0503 -0.26826,-0.0335 -0.43591,-0.0838 -0.16766,-0.0671 -0.23472,-0.16766 -0.0671,-0.1006 -0.0671,-0.23472 v -20.0854 q 0,-0.65386 0.33532,-0.90535 0.35208,-0.26825 0.73769,-0.26825 h 4.61059 q 0.82152,0 1.35803,0.0503 0.55327,0.0335 0.98918,0.0838 1.25743,0.21795 2.21308,0.68739 0.97241,0.46944 1.62628,1.19037 0.65386,0.72093 0.97241,1.65981 0.33532,0.92212 0.33532,2.04543 0,1.08977 -0.30179,1.96159 -0.28501,0.85506 -0.83828,1.52569 -0.55327,0.65386 -1.3245,1.14007 -0.77123,0.48621 -1.72687,0.82152 0.5365,0.23472 0.97241,0.60357 0.43591,0.35208 0.80476,0.85506 0.38561,0.50297 0.72093,1.15683 0.33531,0.65387 0.67063,1.47539 l 1.94483,4.77825 q 0.23472,0.60356 0.30178,0.85505 0.0671,0.23472 0.0671,0.36885 z m -4.34233,-15.24009 q 0,-1.2742 -0.57004,-2.14602 -0.57003,-0.88858 -1.9113,-1.2742 -0.41914,-0.11736 -0.95564,-0.16765 -0.51974,-0.0503 -1.3748,-0.0503 h -2.43103 v 7.30988 h 2.81664 q 1.14008,0 1.9616,-0.26826 0.83829,-0.28502 1.39156,-0.77122 0.55327,-0.50298 0.80476,-1.17361 0.26825,-0.67063 0.26825,-1.45862 z"
             id="path10639" />
        </g>
        <g
           id="path10522"
           transform="translate(3.2170567,0.4962624)">
          <path
             style="color:#000000;fill:#004b69;stroke-width:2.5;"
             d="m 88.338764,229.53356 h 31.638586 0.25722"
             id="path10659" />
          <path
             style="color:#000000;fill:#004b69;"
             d="m 88.337891,228.2832 v 2.5 h 31.638669 0.25782 v -2.5 h -0.25782 z"
             id="path10661" />
        </g>
        <path
           style="color:#000000;fill:#004b69;"
           d="m 107.68555,178.16992 c -28.015967,0 -50.755863,22.7399 -50.755863,50.75586 10e-7,28.01597 22.739896,50.75391 50.755863,50.75391 28.01596,0 50.7539,-22.73794 50.7539,-50.75391 0,-28.01596 -22.73794,-50.75586 -50.7539,-50.75586 z m 0,2.57227 c 26.62533,0 48.18164,21.55826 48.18164,48.18359 0,26.62533 -21.55631,48.18164 -48.18164,48.18164 -26.625335,0 -48.181644,-21.55631 -48.181644,-48.18164 0,-26.62533 21.556309,-48.18359 48.181644,-48.18359 z"
           id="circle10512" />
      </g>
    </svg>
</cql-builder-and-or-icon>
