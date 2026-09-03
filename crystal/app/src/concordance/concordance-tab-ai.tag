<concordance-tab-ai>
   <div class="concordance-tab-basic card-content">
      <div class="mb-4">
         <raw-html content={_("aiSearchHelp", [`<a href="` + config.links.cqlManual +`" target="_blank">` + _("cql") + `</a>`])}/>
         <button type="button" class="button_reset link" onclick={onShowMoreInfoClick}>{_("moreAboutAiSearch")}</button>
      </div>
      <div if={chat.length}
            class="chatContainer">
         <virtual each={record, r_idx in chat}>
            <div if={record.role == "user"}
                  class="userRow">
               <div class="userBubble">
                  {record.content}
                  <button type="button" 
                        if={r_idx >= (chat.length - 2)}
                        class="btn btn-flat btn-floating btn-small material-clickable tooltipped {isLoading || (r_idx == chat.length - 1) ? 'disabled' : ''}"
                        data-tooltip={_("editPrompt")}
                        onclick={onEditLastPromptClick}
                        aria-label={_("editPrompt")}>
                     <i class="material-icons" aria-hidden="true">edit</i>
                  </button>
               </div>
            </div>

            <div if={record.role == "assistant"}
                  class="assistantRow">
               <div class="assistantBubble">
                  <div class="concordance-result">
                     <virtual if={!record.items.length}>
                        <div if={record.error}
                              class="emptyContent">
                           <i class="material-icons notranslate" aria-hidden="true">warning</i>
                           <div class="title">error</div>
                           {error}
                        </div>
                        <div if={!record.error}
                              class="emptyContent">
                           <div class="title">{_("nothingFound")}</div>
                        </div>
                     </virtual>
                     <virtual if={record.items.length}>
                        <div class="center-align grey-text">{_("sampleResults")}</div>
                        <div class="table result-table displayKwic">
                           <div each={item, i_idx in record.items}
                                 if={i_idx < record.displayCount}
                                 class="tr tr-{i_idx + 1}">
                              <div class="td leftCol _t right-align">
                                 <concordance-result-items data={item.Left} class="leftCtx"/>
                              </div>
                              <div class="td center-align middle _t rtlNode">
                                 <concordance-result-items data={item.Kwic} class="kwicWrapper"/>
                              </div>
                              <div class="td rightCol _t left-align">
                                 <concordance-result-items data={item.Right} class="rightCtx"/>
                              </div>
                           </div>
                        </div>
                     </virtual>
                     <div class="concordanceBar flex alignCenter gap20">
                        <a if={record.items.length == 20}
                              href="{getAllResultsLink(record.content)}"
                              class="btn">{_("viewAllResults")}</a>
                        <div class="ml-auto">
                           <button type="button" 
                                 class="btn-flat"
                                 onclick={onShowCqlClick.bind(this, record.content)}>
                              {_("showCql")}
                           </button>
                           <button type="button" 
                                 if={record.items.length > record.displayCount}
                                 class="btn btn-flat"
                                 onclick={onShowMoreRowsClick.bind(this, record)}>
                              {_("moreExamples")}
                              <i class="material-icons right">keyboard_arrow_down</i>
                           </button>
                           <button type="button" 
                                 if={record.displayCount > 5}
                                 class="btn btn-flat"
                                 onclick={onShowLessRowsClick.bind(this, record)}>
                              {_("lessExamples")}
                              <i class="material-icons right">keyboard_arrow_up</i>
                           </button>
                        </div>
                     </div>
                  </div>
               </div>
            </div>
         </virtual>

         <div if={isLoading}
               class="assistantRow">
            <div class="assistantBubble">
               <div class="thinkingWrapper">
                  <span class="grey-text text-darken-2">
                     {_("thinking")}
                  </span>
                  <div class="thinkingAnimation">
                     <span></span>
                     <span></span>
                     <span></span>
                  </div>
               </div>
            </div>
         </div>
      </div>

      <div class="promptBar flex gap20">
         <div class="promptWrapper relative flex1">
            <ui-textarea class="mainFormField"
                  label={_("describePrompt")}
                  riot-value={prompt}
                  name="prompt"
                  disabled={isLoading}
                  on-submit={onPromptSubmit}
                  on-input={onPromptInput}
                  style="max-width: unset;"></ui-textarea>
            <div id="examplePrompt"
                  class="examplePrompt grey-text">
            </div>
         </div>
         <div class="modeWrapper">
            <ui-select on-change={onModeChange}
                  inline=1
                  disabled={isLoading}
                  label="{_("searchMode")}"
                  options={modelOptionList}/>
         </div>
         <button type="button" 
               id="btnSendPrompt"
               class="btn btn-floating mt-6 disabled"
               onclick={onPromptSubmit}
               aria-label={_("submit")}>
            <i class="material-icons" aria-hidden="true">arrow_upward</i>
         </button>
         <button type="button" 
               class="startNewChatBtn {chat.length ? "" : "disabled"} btn btn-floating btn-flat mt-6 tooltipped"
               data-tooltip={_("startNewChat")}
               onclick={onStartNewChatClick}
               aria-label={_("startNewChat")}>
            <i class="material-icons" aria-hidden="true">chat</i>
         </button>
      </div>
   </div>

   <script>
      const {Connection} = require("core/Connection.js")
      const {AppStore} = require("core/AppStore")

      require("concordance/concordance-result.tag")
      require("concordance/concordance-result.scss")

      this.mixin("feature-child")
      this.mixin("tooltip-mixin")

      this.chat = []
      this.prompt = ""
      this.model = "fast" //or standard
      this.modelOptionList = [{
         value: "fast",
         label: _("quickResponse")
      }, {
         value: "standard",
         label: _("thinkDeeper")
      }]
      this.placeholderList = Array.from({length: 8}).map((x, idx) => _(`aiPromptExample${idx}`))


      onPromptInput(value){
         this.prompt = value.trim()
         this.refreshSearchButtonDisable()
         this.stopPlaceholderAnimation()
      }

      onPromptSubmit(){
         if(this.prompt){
            this.chat.push({
               role: "user",
               content: this.prompt
            })
            this.reload()
            this.prompt = ""
            this.update()
            setTimeout(() => {
               if(this.activeRequest){
                  this.isLoading = true
                  this.update()
               }
            }, 700)
         }
      }

      onModeChange(model){
         this.model = model
      }

      onStartNewChatClick(){
         this.startNewChat()
         this.update()
         this.focusInput()
      }

      onEditLastPromptClick(){
         let lastPrompt = this.chat[this.chat.length - 2]
         this.prompt = lastPrompt.content
         this.chat = this.chat.slice(0, this.chat.length - 2)
         this.update()
         this.focusInput()
      }

      onShowCqlClick(cql){
         Dispatcher.trigger("openDialog", {
            small: true,
            title: "CQL",
            content: `<div class="monospace">${window.htmlEscape(cql)}</div>`,
            showCloseButton: false,
            buttons: [{
               label: _("copyCql"),
               onClick: (dialog, modal) => {
                  window.copyToClipboard(cql, SkE.showToast.bind(null, _("copied")))
                  modal.close()
               }
            }, {
               label: "close",
               onClick: (dialog, modal) => {modal.close()}
            }]
         })
      }

      onShowMoreRowsClick(record){
         record.displayCount = 20
      }

      onShowLessRowsClick(record){
         record.displayCount = 5
      }

      onShowMoreInfoClick(){
         Dispatcher.trigger("openDialog", {
            title: _("aiSearch"),
            class: "lazy-dialog-dialog",
            tag: "preloader-spinner",
            opts: {center: 1},
            onOpen: (dialog, modal) => {
               $(modal).find(".preloader-container").addClass("centerSpinner")
                  window.TextLoader.loadAndInsert("conc_ai_search", dialog.contentNode[0].parentNode)
            }
         })
      }

      startNewChat(){
         this.chat = []
         this.isLoading = false
         this.cancelPreviousRequest()
      }

      reload(){
         this.cancelPreviousRequest()
         this.activeRequest = Connection.get({
            url: this.store.getRequestUrl(),
            data: this.store.getRequestData({
               fromp: 1,
               pagesize: 20,
               structs: "",
               viewmode: "kwic",
               concordance_query: [{
                  queryselector: "nl2cql",
                  model: this.model,
                  prompt: this.chat.map(record => {
                     return {
                        role: record.role,
                        content: record.content
                     }
                  })
               }]
            }),
            done: (payload) => {
               this.chat.push({
                  role: "assistant",
                  content: payload.request.concordance_query[0].cql,
                  items: payload.Lines || [],
                  error: payload.error || "",
                  displayCount: 5
               })
            },
            fail: (payload) => {
               SkE.showError(window.getPayloadError(payload))
            },
            always: () =>{
               this.activeRequest = null
               this.isLoading = false
               this.update()
               this.focusInput()
            }
         })
         this.update()
      }

      cancelPreviousRequest(){
         this.activeRequest && Connection.abortRequest(this.activeRequest)
      }

      startPlaceholderAnimation(){
         this.nextPlaceholderHandle = setTimeout(() => {
            this.placeholder = this.getNextPlaceholder()
            this.placeholderNode.innerHTML = ""
            this.animHandle = setInterval(() => {
               let placeholder = this.placeholderNode.innerHTML
               if(placeholder.length < this.placeholder.length){
                  this.placeholderNode.innerHTML = this.placeholder.substring(0, placeholder.length + 1)
               } else {
                  clearInterval(this.animHandle)
                  this.startPlaceholderAnimation()
               }
            }, 20)
         }, this.nextPlaceholderHandle ? 4000 : 2000)
      }

      stopPlaceholderAnimation(){
         clearTimeout(this.nextPlaceholderHandle)
         clearInterval(this.animHandle)
         this.nextPlaceholderHandle = null
         this.animHandle = null
         this.placeholderNode.innerHTML = ""
      }

      getNextPlaceholder(){
         let newPlaceholder
         do {
            newPlaceholder = this.placeholderList[Math.floor(Math.random() * this.placeholderList.length)]
         } while(newPlaceholder == this.placeholder)
         return newPlaceholder
      }

      getAllResultsLink(cql){
         return this.store.getUrlToResultPage({
            tab: "advanced",
            queryselector: "cql",
            cql: cql
         })
      }

      onResizeDebounced(){
         this.resizeHandle && clearTimeout(this.resizeHandle)
         this.resizeHandle = setTimeout(() => {
             clearTimeout(this.resizeHandle)
             this.centerKwic()
         }, 200)
      }

      onUpdated(){
         this.centerKwic()
         this.refreshSearchButtonDisable()
      }

      centerKwic(){
         this.root.querySelectorAll(".result-table").forEach(table => {
            let bubbleWidth = table.closest(".assistantBubble").clientWidth
            let leftContextWidth = table.querySelector(".leftCol").clientWidth
            let kwicWidth = table.querySelector(".middle").clientWidth
            table.style["margin-left"] = `-${leftContextWidth - ((bubbleWidth - 32) / 2) + (kwicWidth / 2)}px`
         })
      }

      refreshSearchButtonDisable(){
         $("#btnSendPrompt").toggleClass("disabled", this.prompt === "")
      }

      focusInput(){
         delay(() => {
            $("textarea[name=\"prompt\"]", this.root).focus()
         }, 1) // call asynchronously so child tags are mounted
      }

      this.on("updated", this.onUpdated)

      this.on("mount", () => {
         this.refreshSearchButtonDisable()
         this.focusInput()
         AppStore.on("corpusChanged", this.startNewChat)
         this.placeholderNode = this.root.querySelector("#examplePrompt")
         this.startPlaceholderAnimation()
         window.addEventListener("resize", this.onResizeDebounced)
      })

      this.on("before-unmount", () => {
         this.cancelPreviousRequest()
         AppStore.off("corpusChanged", this.startNewChat)
         window.removeEventListener("resize", this.onResizeDebounced)
      })
   </script>

   <style>
      .chatContainer{
         display: flex;
         gap: 20px;
         margin-bottom: 30px;
         flex-direction: column;
         padding: 20px;
      }
      .itm{
         margin: 0 2px;
      }
      .userRow,
      .assistantRow{
         display: flex;
         width: 100%;
      }
      .userRow{
         padding-left: 80px;
      }
      .assistantRow{
         padding-right: 80px;
      }
      .userBubble{
         margin-left: auto;
      }
      .userBubble,
      .assistantBubble{
         border-radius: 23px;
         display: inline-block;
         padding: 10px 20px;
         max-width: 100%;
      }
      .userBubble{
         background-color: #00000012;
      }
      .assistantBubble{
         background-color: #ffffffc4;
      }
      .promptBar{
         border-radius: 23px;
         background-color: #00000012;
         padding: 15px 20px;
         flex-wrap: wrap;
      }
      .promptBar .input-field{
         margin-top: 20px;
         margin-bottom: 0;
      }
      .promptBar ui-textarea{
         margin-bottom: 0;
      }
      .promptBar ui-textarea textarea.materialize-textarea{
         padding: 0.8rem 0 0.6rem 0;
      }
      .promptBar ui-select .select-wrapper input.select-dropdown{
         line-height: 3rem;
         height: 3rem;
         margin: 0;
      }
      .promptBar .modeWrapper{
         width: 180px;
      }
      /* Materialize's default disabled colors (#DFDFDF bg / #9F9F9F icon) are
         nearly invisible on the light AI panel - keep them muted but visible.
         Icons are colored directly to beat the global `button.disabled i` rule. */
      .promptBar #btnSendPrompt.disabled{
         background-color: #8A8A8A !important;
      }
      .promptBar #btnSendPrompt.disabled i{
         color: #ffffff !important;
      }
      /* Flat buttons keep no background - just a darker, visible icon. */
      .promptBar .startNewChatBtn.disabled,
      .userBubble .btn.disabled{
         background-color: transparent !important;
      }
      .promptBar .startNewChatBtn.disabled i,
      .userBubble .btn.disabled i{
         color: #757575 !important;
      }
      @media screen and (max-width: 800px){
         .promptBar{
            gap: 0;
         }
         .promptBar .promptWrapper{
            min-width: calc(100% - 60px);
         }
         .promptBar #btnSendPrompt{
            margin-left: 15px;
         }
         .promptBar .modeWrapper{
            order: 1;
         }
         .promptBar .startNewChatBtn{
            order: 2;
         }
      }
      .promptBar .examplePrompt{
         position: absolute;
         margin-top: 20px;
         top: 11px;
         right: 0px;
         left: 1px;
         pointer-events: none;
         overflow: hidden;
         z-index: 10;
         white-space: nowrap;
      }
      .thinkingWrapper{
         display: flex;
         gap: 10px;
         align-items: baseline;
      }
      .thinkingAnimation{
         background-color: var(--main-color);
         overflow: hidden;
         width: 100%;
         height: 100%;
         top: 0; left: 0;
         display: flex;
         align-items: center;
         align-content: center;
         justify-content: center;
      }
      .thinkingAnimation > span{
         border-radius: 100%;
         border: 3px solid #004B69;
         margin: 5px;
      }
      .thinkingAnimation > span:nth-child(1){
         animation: preloader .6s ease-in-out alternate infinite;
      }
      .thinkingAnimation > span:nth-child(2){
         animation: preloader .6s ease-in-out alternate .2s infinite;
      }
      .thinkingAnimation > span:nth-child(3){
            animation: preloader .6s ease-in-out alternate .4s infinite;
         }
      @keyframes preloader {
         100% { transform: scale(1.5); }
      }
      .concordance-result .table.result-table{
         margin-bottom: 0;
         margin-top: 5px;
      }
      .kwicWrapper .itm span{
         cursor: default!important;
      }
      .kwicWrapper .itm{
         text-decoration: none!important;
      }
      .concordanceBar{
         border-top: 1px solid #BDBDBD;
         margin-top: 10px;
         padding-top: 10px;
      }
      .concordance-result{
         padding: 0;
         overflow: hidden;
         position: relative;
         max-width: 100%;
      }
      concordance-result-items{
         white-space: nowrap;
      }
      .emptyContent{
         background-color: unset;
         padding: 10px 50px;
      }
   </style>
</concordance-tab-ai>

